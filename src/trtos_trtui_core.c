// libtrtos_trtui core: the connection to the WM, event handling and sending frames. See trtos_trtui.h.
#include "trtos_trtui_priv.h"

#define S trtos_trtui_s
struct trtos_trtui_state trtos_trtui_s;
static uint32_t pixels[TRTOS_WM_MAX_PX];

void trtos_trtui_mark(int y0, int y1) {
    if (y0 < 0) y0 = 0;
    if (y1 > S.surf.h) y1 = S.surf.h;
    if (y0 >= y1) return;
    if (S.dirty0 >= S.dirty1) { S.dirty0 = y0; S.dirty1 = y1; return; }
    if (y0 < S.dirty0) S.dirty0 = y0;
    if (y1 > S.dirty1) S.dirty1 = y1;
}

void trtos_trtui_apply_unit(void) {
    int u = S.surf.w / 160 < S.surf.h / 100 ? S.surf.w / 160 : S.surf.h / 100;
    S.unit = S.fixed_unit ? S.fixed_unit : u < 1 ? 1 : u;
    S.relayout = 1;
}
TRTOS_API int trtos_trtui_wm_unit(void) { return S.wm_unit; }
TRTOS_API void trtos_trtui_set_unit(int unit) { S.fixed_unit = unit < 0 ? 0 : unit; trtos_trtui_apply_unit(); }
static const uint32_t default_colors[TRTOS_TRTUI_COLOR_COUNT] = {
    [TRTOS_TRTUI_COLOR_BG] = TRTOS_TRTUI_BG, [TRTOS_TRTUI_COLOR_TEXT] = TRTOS_TRTUI_TEXTCOL, [TRTOS_TRTUI_COLOR_BUTTON] = TRTOS_TRTUI_BTN,
    [TRTOS_TRTUI_COLOR_BUTTON_HOT] = TRTOS_TRTUI_BTN_HOT, [TRTOS_TRTUI_COLOR_BUTTON_DOWN] = TRTOS_TRTUI_BTN_DOWN,
    [TRTOS_TRTUI_COLOR_BUTTON_ACTIVE] = TRTOS_TRTUI_BTN_ACTIVE, [TRTOS_TRTUI_COLOR_RING] = TRTOS_TRTUI_RING,
    [TRTOS_TRTUI_COLOR_TRACK] = TRTOS_TRTUI_TRACK, [TRTOS_TRTUI_COLOR_SEPARATOR] = TRTOS_TRTUI_SEP,
};
TRTOS_API void trtos_trtui_set_color(int slot, uint32_t color) {
    if (slot < 0 || slot >= TRTOS_TRTUI_COLOR_COUNT) return;
    if (slot == TRTOS_TRTUI_COLOR_BG) S.bg = color; else S.col[slot] = color;
    S.relayout = 1;
}
TRTOS_API void trtos_trtui_set_bg(uint32_t color) { trtos_trtui_set_color(TRTOS_TRTUI_COLOR_BG, color); }
TRTOS_API void trtos_trtui_set_event_hook(trtos_trtui_event_fn fn) { S.hook = fn; }
TRTOS_API void trtos_trtui_set_resize_fn(trtos_trtui_resize_fn fn) { S.resize = fn; }
TRTOS_API void trtos_trtui_window_size(int *w, int *h) { *w = S.surf.w; *h = S.surf.h; }

static int configure(const struct trtos_wm_msg *m) {
    if (m->a == 0 || m->b == 0 || m->a > 16384 || m->b > 16384 || m->a * m->b > TRTOS_WM_MAX_PX) return -1;
    S.surf = (struct trtos_gfx_surface){pixels, (int)m->a, (int)m->b};
    S.wm_unit = (int)m->c;
    trtos_trtui_apply_unit();
    return 0;
}

TRTOS_API int trtos_trtui_open(void) {
    struct trtos_wm_msg ev;
    if (SYS(read, 0, &ev, 16) != 16 || ev.type != TRTOS_WM_EV_CONFIGURE) return -1;
    trtos_trtui_tree_reset();
    for (int i = 0; i < TRTOS_TRTUI_COLOR_COUNT; i++) S.col[i] = default_colors[i];
    S.bg = default_colors[TRTOS_TRTUI_COLOR_BG];
    return configure(&ev);
}

static void set_hover(struct trtos_trtui_widget *w) {
    if (w == S.hover) return;
    struct trtos_trtui_widget *old = S.hover;
    S.hover = w;
    if (old) trtos_trtui_redraw(old);
    if (w) trtos_trtui_redraw(w);
}
static void set_pressed(struct trtos_trtui_widget *w) {
    struct trtos_trtui_widget *old = S.pressed;
    S.pressed = w;
    if (old) trtos_trtui_redraw(old);
    if (w) trtos_trtui_redraw(w);
}
static void set_focus(struct trtos_trtui_widget *w) {
    struct trtos_trtui_widget *old = S.focus;
    S.focus = w;
    if (w) trtos_trtui_reveal(w);
    if (old) trtos_trtui_redraw(old);
    if (w) trtos_trtui_redraw(w);
}
static void activate(struct trtos_trtui_widget *w) {
    if (w->kind == TRTOS_TRTUI_INPUT) return;      // an input is not clicked: Enter calls its fn, see handle()
    if (w->toggle) { w->checked = !w->checked; trtos_trtui_redraw(w); }
    if (w->fn) w->fn(w, w->user);
}
TRTOS_API void trtos_trtui_set_focus(trtos_trtui_widget *w) {
    if (w && trtos_trtui_focusable(w) && trtos_trtui_visible(w)) set_focus(w);
}

// Returns 1 to go on, 0 when the window should close.
static int handle(const struct trtos_wm_msg *m) {
    if (S.hook && m->type != TRTOS_WM_EV_CLOSE && m->type != TRTOS_WM_EV_CONFIGURE && S.hook(m->type, m->a, m->b, m->c)) return 1;
    switch (m->type) {
    case TRTOS_WM_EV_CLOSE: return 0;
    case TRTOS_WM_EV_CONFIGURE:
        if (configure(m) != 0) return 0;
        if (S.resize) S.resize(S.surf.w, S.surf.h);
        return 1;
    case TRTOS_WM_EV_MOTION:
        if (S.drag) { trtos_trtui_scroll_drag(m->b); break; }
        set_hover(trtos_trtui_hit(m->a, m->b)); break;
    case TRTOS_WM_EV_LEAVE: set_hover(0); break;
    case TRTOS_WM_EV_FOCUS:
        S.window_focused = m->a != 0;
        if (S.focus) trtos_trtui_redraw(S.focus);
        break;
    case TRTOS_WM_EV_BUTTON:
        if ((m->c & 0xff) != 0) break;                                   // left button only
        if (!(m->c & TRTOS_WM_PRESSED) && S.drag) { S.drag = 0; break; }      // end of a thumb drag
        if ((m->c & TRTOS_WM_PRESSED) && trtos_trtui_scroll_press(m->a, m->b)) break;   // a scroll bar took it
        set_hover(trtos_trtui_hit(m->a, m->b));
        if (m->c & TRTOS_WM_PRESSED) {
            set_pressed(S.hover);
            if (S.hover) set_focus(S.hover);
            if (S.hover && S.hover->kind == TRTOS_TRTUI_INPUT) trtos_trtui_input_click(S.hover, m->a);
        }
        else { struct trtos_trtui_widget *w = S.pressed; set_pressed(0); if (w && w == S.hover) activate(w); }
        break;
    case TRTOS_WM_EV_KEY:
        if (!(m->c & TRTOS_WM_PRESSED)) break;
        if (m->a == '\t') set_focus(trtos_trtui_next_button(S.focus));
        else if (m->a == TRTOS_KEY_UP || m->a == TRTOS_KEY_DOWN) trtos_trtui_scroll_key(S.focus, m->a);
        else if (S.focus && S.focus->kind == TRTOS_TRTUI_INPUT) {
            if ((m->a == '\r' || m->a == '\n') && S.focus->fn) S.focus->fn(S.focus, S.focus->user);
            else trtos_trtui_input_key(S.focus, m->a);
        }
        else if ((m->a == '\r' || m->a == '\n' || m->a == ' ') && S.focus) activate(S.focus);
        break;
    }
    return 1;
}

// Lay out and redraw everything if the tree changed, then send the rows that changed: header, then pixels.
static void flush(void) {
    if (S.relayout) {
        S.relayout = 0;
        if (!S.focus || !trtos_trtui_visible(S.focus)) S.focus = trtos_trtui_next_button(0);   // nothing yet, or hidden since
        trtos_trtui_layout();
        trtos_trtui_draw_all();
    }
    if (S.dirty0 >= S.dirty1) return;
    uint32_t head[4] = {TRTOS_WM_REQ_PIXELS, (uint32_t)S.dirty0, (uint32_t)(S.dirty1 - S.dirty0), (uint32_t)S.surf.w};
    SYS(write, 1, head, 16);
    SYS(write, 1, S.surf.px + S.dirty0 * S.surf.w, (S.dirty1 - S.dirty0) * S.surf.w * 4);
    S.dirty0 = S.dirty1 = 0;
}

TRTOS_API int trtos_trtui_run(void) {
    for (;;) {
        struct trtos_wm_msg ev;
        struct pollfd p = {0, TRTOS_POLLIN, 0};
        while (SYS(trtos_poll, &p, 1, 0) > 0 && (p.revents & TRTOS_POLLIN))   // everything already waiting, before a frame
            if (SYS(read, 0, &ev, 16) != 16 || !handle(&ev)) return 0;
        flush();
        if (SYS(read, 0, &ev, 16) != 16 || !handle(&ev)) return 0;            // then sleep until the next event
    }
}
