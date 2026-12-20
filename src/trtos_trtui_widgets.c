// libtrtos_trtui widgets: the tree, layout (boxes centre their content) and drawing. See trtos_trtui.h.
#include "trtos_trtui_priv.h"

#define MAX_WIDGETS 64
static struct trtos_trtui_widget pool[MAX_WIDGETS];
static int used;
#define S trtos_trtui_s

static void copy_text(char *dst, const char *src) {
    int i = 0;
    for (; src && src[i] && i < TRTOS_TRTUI_TEXT - 1; i++) dst[i] = src[i];
    dst[i] = 0;
}
static struct trtos_trtui_widget *add(struct trtos_trtui_widget *parent, int kind) {
    if (!parent || parent->kind != TRTOS_TRTUI_BOX || used == MAX_WIDGETS) return 0;
    struct trtos_trtui_widget *w = &pool[used++];
    *w = (struct trtos_trtui_widget){.kind = kind, .size = 1, .parent = parent};
    if (parent->last) parent->last->next = w; else parent->first = w;
    parent->last = w;
    S.relayout = 1;
    return w;
}

void trtos_trtui_tree_reset(void) {
    pool[0] = (struct trtos_trtui_widget){.kind = TRTOS_TRTUI_BOX};
    used = 1;
    S.hover = S.pressed = S.focus = 0;
    S.relayout = 1;
}
TRTOS_API trtos_trtui_widget *trtos_trtui_root(void) { return &pool[0]; }
TRTOS_API trtos_trtui_widget *trtos_trtui_box(trtos_trtui_widget *parent, int horizontal) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_BOX);
    if (w) w->horizontal = horizontal != 0;
    return w;
}
TRTOS_API trtos_trtui_widget *trtos_trtui_stack(trtos_trtui_widget *parent) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_BOX);
    if (w) w->stack = 1;
    return w;
}
TRTOS_API trtos_trtui_widget *trtos_trtui_label(trtos_trtui_widget *parent, const char *text, int size) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_LABEL);
    if (w) { w->size = size < 1 ? 1 : size; copy_text(w->text, text); }
    return w;
}
TRTOS_API trtos_trtui_widget *trtos_trtui_button(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_BUTTON);
    if (w) { copy_text(w->text, text); w->fn = fn; w->user = user; }
    return w;
}
TRTOS_API trtos_trtui_widget *trtos_trtui_input(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_INPUT);
    if (!w) return 0;
    copy_text(w->text, text);
    for (w->cursor = 0; w->text[w->cursor]; w->cursor++) {}
    w->fn = fn;
    w->user = user;
    return w;
}
TRTOS_API const char *trtos_trtui_get_text(const trtos_trtui_widget *w) {
    return w && (w->kind == TRTOS_TRTUI_LABEL || w->kind == TRTOS_TRTUI_BUTTON || w->kind == TRTOS_TRTUI_INPUT) ? w->text : "";
}
TRTOS_API trtos_trtui_widget *trtos_trtui_separator(trtos_trtui_widget *parent) {
    return add(parent, TRTOS_TRTUI_SEPARATOR);
}
TRTOS_API trtos_trtui_widget *trtos_trtui_checkbox(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user) {
    struct trtos_trtui_widget *w = trtos_trtui_button(parent, text, fn, user);
    if (w) w->toggle = 1;
    return w;
}
TRTOS_API int trtos_trtui_get_checked(const trtos_trtui_widget *w) { return w && w->toggle && w->checked; }
TRTOS_API void trtos_trtui_set_checked(trtos_trtui_widget *w, int checked) {
    if (!w || !w->toggle || w->checked == (checked != 0)) return;
    w->checked = checked != 0;
    if (!S.relayout && trtos_trtui_visible(w)) trtos_trtui_redraw(w);
}
static int clamp_percent(int p) { return p < 0 ? 0 : p > 100 ? 100 : p; }
TRTOS_API trtos_trtui_widget *trtos_trtui_progress(trtos_trtui_widget *parent, int percent) {
    struct trtos_trtui_widget *w = add(parent, TRTOS_TRTUI_PROGRESS);
    if (w) w->value = clamp_percent(percent);
    return w;
}
TRTOS_API void trtos_trtui_set_progress(trtos_trtui_widget *w, int percent) {
    if (!w || w->kind != TRTOS_TRTUI_PROGRESS || w->value == clamp_percent(percent)) return;
    w->value = clamp_percent(percent);
    if (!S.relayout && trtos_trtui_visible(w)) trtos_trtui_redraw(w);   // only the bar repaints; a pending layout redraws everything anyway
}
TRTOS_API void trtos_trtui_set_text(trtos_trtui_widget *w, const char *text) {
    if (!w || w->kind == TRTOS_TRTUI_BOX || w->kind == TRTOS_TRTUI_SEPARATOR || w->kind == TRTOS_TRTUI_PROGRESS) return;
    copy_text(w->text, text);
    if (w->kind == TRTOS_TRTUI_INPUT) { for (w->cursor = 0; w->text[w->cursor]; w->cursor++) {} w->scroll = 0; }
    S.relayout = 1;
}

TRTOS_API void trtos_trtui_set_hidden(trtos_trtui_widget *w, int hidden) {
    if (!w || w == &pool[0] || w->hidden == (hidden != 0)) return;
    w->hidden = hidden != 0;
    S.relayout = 1;
}
TRTOS_API void trtos_trtui_set_active(trtos_trtui_widget *w, int active) {
    if (!w || w->active == (active != 0)) return;
    w->active = active != 0;
    S.relayout = 1;
}

TRTOS_API void trtos_trtui_set_layout(trtos_trtui_widget *box, int horizontal, int align, int stretch) {
    if (!box || box->kind != TRTOS_TRTUI_BOX) return;
    box->horizontal = horizontal != 0;
    box->align = align;
    box->stretch = stretch != 0;
    S.relayout = 1;
}

// ---- layout ----
#define PAD (2 * S.unit)   // inside a box
#define GAP (2 * S.unit)   // between children
static void measure(struct trtos_trtui_widget *w) {
    if (w->hidden) { w->w = w->h = 0; return; }
    if (w->kind == TRTOS_TRTUI_LABEL) {
        w->w = trtos_gfx_text_width(w->text, S.unit * w->size);
        w->h = TRTOS_GFX_GLYPH_H * S.unit * w->size;
    } else if (w->kind == TRTOS_TRTUI_BUTTON) {
        w->w = trtos_gfx_text_width(w->text, S.unit) + (w->toggle ? 13 : 8) * S.unit;   // checkbox: 2 + square 7 + 2 before the text, 2 after
        w->h = TRTOS_GFX_GLYPH_H * S.unit + 4 * S.unit;
    } else if (w->kind == TRTOS_TRTUI_INPUT) {
        w->w = 40 * S.unit;
        w->h = TRTOS_GFX_GLYPH_H * S.unit + 4 * S.unit;
    } else if (w->kind == TRTOS_TRTUI_SEPARATOR) {
        w->w = 0;                                    // place() makes it as wide (or tall) as the inside of its box
        w->h = S.unit;
        if (w->parent && w->parent->horizontal) { w->w = S.unit; w->h = 0; }
    } else if (w->kind == TRTOS_TRTUI_PROGRESS) {
        w->w = 40 * S.unit;
        w->h = 3 * S.unit;
    } else {
        int n = 0;
        w->cw = w->ch = 0;
        for (struct trtos_trtui_widget *c = w->first; c; c = c->next) {
            measure(c);
            if (c->hidden) continue;
            n++;
            if (w->stack) { if (c->w > w->cw) w->cw = c->w; if (c->h > w->ch) w->ch = c->h; }
            else if (w->horizontal) { w->cw += c->w; if (c->h > w->ch) w->ch = c->h; }
            else { w->ch += c->h; if (c->w > w->cw) w->cw = c->w; }
        }
        if (n > 1 && !w->stack) { if (w->horizontal) w->cw += (n - 1) * GAP; else w->ch += (n - 1) * GAP; }
        w->w = w->cw + 2 * PAD;
        w->h = w->ch + 2 * PAD;
    }
}
// Children go one after another along the box's direction (starting at the padding, or centred as a group), and are centred
// across it, or made as big as the inside of the box when it stretches.
static void place(struct trtos_trtui_widget *w, int x, int y) {
    w->x = x;
    w->y = y;
    if (w->kind != TRTOS_TRTUI_BOX) return;
    int inner_w = w->w - 2 * PAD, inner_h = w->h - 2 * PAD;
    int cx = x + (w->w - w->cw) / 2, cy = y + (w->h - w->ch) / 2;   // centred content
    if (w->align == TRTOS_TRTUI_START) { if (w->horizontal) cx = x + PAD; else cy = y + PAD; }
    if (w->stack) {                                   // every child at the same place, over the previous ones
        for (struct trtos_trtui_widget *c = w->first; c; c = c->next) {
            if (c->hidden) continue;
            if (w->stretch) { c->w = inner_w; c->h = inner_h; }
            else if (c->kind == TRTOS_TRTUI_SEPARATOR) { if (w->horizontal) c->h = inner_h; else c->w = inner_w; }
            if (w->align == TRTOS_TRTUI_START) place(c, x + PAD, y + PAD);
            else place(c, x + (w->w - c->w) / 2, y + (w->h - c->h) / 2);
        }
        return;
    }
    for (struct trtos_trtui_widget *c = w->first; c; c = c->next) {
        if (c->hidden) continue;
        int st = w->stretch || c->kind == TRTOS_TRTUI_SEPARATOR;   // a separator always fills the cross axis
        if (st) { if (w->horizontal) c->h = inner_h; else c->w = inner_w; }
        if (w->horizontal) {
            place(c, cx, st ? y + PAD : cy + (w->ch - c->h) / 2);
            cx += c->w + GAP;
        } else {
            place(c, st ? x + PAD : cx + (w->cw - c->w) / 2, cy);
            cy += c->h + GAP;
        }
    }
}
TRTOS_API void trtos_trtui_preferred_size(int *w, int *h) {
    measure(&pool[0]);
    *w = pool[0].w;
    *h = pool[0].h;
}
void trtos_trtui_layout(void) {
    struct trtos_trtui_widget *root = &pool[0];
    measure(root);
    root->w = S.surf.w;      // the root fills the window; its content stays centred in it
    root->h = S.surf.h;
    place(root, 0, 0);
}

// ---- drawing ----
// ---- text input ----
static int text_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int input_cols(const struct trtos_trtui_widget *w) {   // characters that fit: 2 units of padding each side, one more for the cursor
    int c = (w->w - 5 * S.unit) / (6 * S.unit);
    return c < 1 ? 1 : c;
}
static void input_fit(struct trtos_trtui_widget *w) {         // scroll sideways so the cursor is in the field
    int cols = input_cols(w);
    if (w->cursor < w->scroll) w->scroll = w->cursor;
    if (w->cursor - w->scroll >= cols) w->scroll = w->cursor - cols + 1;
}
void trtos_trtui_input_key(struct trtos_trtui_widget *w, uint32_t key) {
    int len = text_len(w->text);
    if (key >= 32 && key < 127) {
        if (len >= TRTOS_TRTUI_TEXT - 1) return;
        for (int i = len; i >= w->cursor; i--) w->text[i + 1] = w->text[i];
        w->text[w->cursor++] = (char)key;
    } else if (key == 8) {
        if (w->cursor == 0) return;
        for (int i = w->cursor - 1; i < len; i++) w->text[i] = w->text[i + 1];
        w->cursor--;
    } else if (key == 127) {
        if (w->cursor >= len) return;
        for (int i = w->cursor; i < len; i++) w->text[i] = w->text[i + 1];
    } else if (key == TRTOS_KEY_LEFT) {
        if (w->cursor > 0) w->cursor--;
    } else if (key == TRTOS_KEY_RIGHT) {
        if (w->cursor < len) w->cursor++;
    } else return;
    trtos_trtui_redraw(w);
}
void trtos_trtui_input_click(struct trtos_trtui_widget *w, int x) {
    int c = (x - (w->x + 2 * S.unit)) / (6 * S.unit) + w->scroll, len = text_len(w->text);
    w->cursor = c < 0 ? 0 : c > len ? len : c;
    trtos_trtui_redraw(w);
}

static int is_focus_ring(const struct trtos_trtui_widget *w) { return w == S.focus && S.window_focused; }
static void draw_one(struct trtos_trtui_widget *w) {
    if (w->hidden) return;
    if (w->kind == TRTOS_TRTUI_LABEL) {
        trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, S.bg);
        trtos_gfx_text(&S.surf, w->x, w->y, S.unit * w->size, w->text, S.col[TRTOS_TRTUI_COLOR_TEXT]);
    } else if (w->kind == TRTOS_TRTUI_BUTTON) {
        int u = S.unit, hot = S.hover == w, down = S.pressed == w && hot;
        trtos_gfx_fill(&S.surf, w->x - u, w->y - u, w->w + 2 * u, w->h + 2 * u, is_focus_ring(w) ? S.col[TRTOS_TRTUI_COLOR_RING] : S.bg);
        uint32_t col = down ? S.col[TRTOS_TRTUI_COLOR_BUTTON_DOWN] : hot ? S.col[TRTOS_TRTUI_COLOR_BUTTON_HOT] : w->active ? S.col[TRTOS_TRTUI_COLOR_BUTTON_ACTIVE] : S.col[TRTOS_TRTUI_COLOR_BUTTON];
        if (w->toggle) {                                    // checkbox: background, 7x7 square (frame, inside, mark), then the text
            trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, S.bg);
            trtos_gfx_fill(&S.surf, w->x + 2 * u, w->y + 2 * u, 7 * u, 7 * u, col);
            trtos_gfx_fill(&S.surf, w->x + 3 * u, w->y + 3 * u, 5 * u, 5 * u, S.col[TRTOS_TRTUI_COLOR_TRACK]);
            if (w->checked) trtos_gfx_fill(&S.surf, w->x + 4 * u, w->y + 4 * u, 3 * u, 3 * u, S.col[TRTOS_TRTUI_COLOR_TEXT]);
            trtos_gfx_text(&S.surf, w->x + 11 * u, w->y + 2 * u, u, w->text, S.col[TRTOS_TRTUI_COLOR_TEXT]);
        } else {
            trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, col);
            trtos_gfx_text(&S.surf, w->x + 4 * u, w->y + 2 * u, u, w->text, S.col[TRTOS_TRTUI_COLOR_TEXT]);
        }
    } else if (w->kind == TRTOS_TRTUI_INPUT) {
        int u = S.unit;
        input_fit(w);
        trtos_gfx_fill(&S.surf, w->x - u, w->y - u, w->w + 2 * u, w->h + 2 * u, is_focus_ring(w) ? S.col[TRTOS_TRTUI_COLOR_RING] : S.bg);
        trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, S.col[TRTOS_TRTUI_COLOR_BUTTON]);                  // frame
        trtos_gfx_fill(&S.surf, w->x + u, w->y + u, w->w - 2 * u, w->h - 2 * u, S.col[TRTOS_TRTUI_COLOR_TRACK]);   // inside
        char shown[TRTOS_TRTUI_TEXT];
        int n = 0, cols = input_cols(w);
        for (; n < cols && w->text[w->scroll + n]; n++) shown[n] = w->text[w->scroll + n];
        shown[n] = 0;
        trtos_gfx_text(&S.surf, w->x + 2 * u, w->y + 2 * u, u, shown, S.col[TRTOS_TRTUI_COLOR_TEXT]);
        if (w == S.focus && S.window_focused)                                                              // cursor: a bar one unit wide
            trtos_gfx_fill(&S.surf, w->x + 2 * u + (w->cursor - w->scroll) * 6 * u, w->y + 2 * u - u, u, 9 * u, S.col[TRTOS_TRTUI_COLOR_TEXT]);
    } else if (w->kind == TRTOS_TRTUI_SEPARATOR) {
        trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, S.col[TRTOS_TRTUI_COLOR_SEPARATOR]);
    } else if (w->kind == TRTOS_TRTUI_PROGRESS) {
        int done = w->w * w->value / 100;
        trtos_gfx_fill(&S.surf, w->x, w->y, w->w, w->h, S.col[TRTOS_TRTUI_COLOR_TRACK]);
        trtos_gfx_fill(&S.surf, w->x, w->y, done, w->h, S.col[TRTOS_TRTUI_COLOR_BUTTON_HOT]);
    }
}
static void draw_tree(struct trtos_trtui_widget *w) {
    if (w->hidden) return;
    draw_one(w);
    for (struct trtos_trtui_widget *c = w->first; c; c = c->next) draw_tree(c);
}
void trtos_trtui_draw_all(void) {
    trtos_gfx_fill(&S.surf, 0, 0, S.surf.w, S.surf.h, S.bg);
    draw_tree(&pool[0]);
    trtos_trtui_mark(0, S.surf.h);
}
void trtos_trtui_redraw(struct trtos_trtui_widget *w) {
    struct trtos_trtui_widget *st = 0;                // outermost stack above w: widgets overlap there, so repaint it in order
    for (struct trtos_trtui_widget *a = w->parent; a; a = a->parent) if (a->stack) st = a;
    if (st) {
        int u = S.unit;
        trtos_gfx_fill(&S.surf, st->x - u, st->y - u, st->w + 2 * u, st->h + 2 * u, S.bg);
        draw_tree(st);
        trtos_trtui_mark(st->y - u, st->y + st->h + u);
        return;
    }
    draw_one(w);
    trtos_trtui_mark(w->y - S.unit, w->y + w->h + S.unit);   // includes the focus ring
}

// ---- finding widgets ----
static struct trtos_trtui_widget *hit_in(struct trtos_trtui_widget *w, int x, int y) {
    if (w->hidden) return 0;
    if (trtos_trtui_focusable(w))
        return x >= w->x && y >= w->y && x < w->x + w->w && y < w->y + w->h ? w : 0;
    struct trtos_trtui_widget *top = 0;
    for (struct trtos_trtui_widget *c = w->first; c; c = c->next) {
        struct trtos_trtui_widget *found = hit_in(c, x, y);
        if (found && !w->stack) return found;
        if (found) top = found;                         // in a stack the last child that is hit is the one on top
    }
    return top;
}
struct trtos_trtui_widget *trtos_trtui_hit(int x, int y) { return hit_in(&pool[0], x, y); }

int trtos_trtui_focusable(const struct trtos_trtui_widget *w) { return w->kind == TRTOS_TRTUI_BUTTON || w->kind == TRTOS_TRTUI_INPUT; }

int trtos_trtui_visible(const struct trtos_trtui_widget *w) {
    for (; w; w = w->parent) if (w->hidden) return 0;
    return 1;
}

struct trtos_trtui_widget *trtos_trtui_next_button(struct trtos_trtui_widget *after) {
    struct trtos_trtui_widget *first = 0;
    int seen = after == 0;
    for (int i = 0; i < used; i++) {      // pool order is creation order, which is tree order for a tree built top to bottom
        struct trtos_trtui_widget *w = &pool[i];
        if (!trtos_trtui_focusable(w) || !trtos_trtui_visible(w)) continue;
        if (!first) first = w;
        if (seen) return w;
        if (w == after) seen = 1;
    }
    return first;
}
