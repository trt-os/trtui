// Private to libtrtos_trtui: state shared by trtos_trtui_core.c (connection, events, frames) and trtos_trtui_widgets.c (tree,
// layout, drawing).
#pragma once
#include "trtos_gfx.h"
#include "trtos_trtui.h"
#include "trtos_wm.h"

// Default colours (the slots in trtos_trtui.h)
#define TRTOS_TRTUI_BG TRTOS_GFX_RGB(24, 28, 40)
#define TRTOS_TRTUI_TEXTCOL TRTOS_GFX_RGB(255, 255, 255)
#define TRTOS_TRTUI_BTN TRTOS_GFX_RGB(70, 110, 190)
#define TRTOS_TRTUI_BTN_HOT TRTOS_GFX_RGB(100, 140, 220)
#define TRTOS_TRTUI_BTN_DOWN TRTOS_GFX_RGB(40, 70, 140)
#define TRTOS_TRTUI_BTN_ACTIVE TRTOS_GFX_RGB(34, 56, 112)
#define TRTOS_TRTUI_RING TRTOS_GFX_RGB(240, 200, 60)
#define TRTOS_TRTUI_TRACK TRTOS_GFX_RGB(50, 58, 82)     // progress bar background
#define TRTOS_TRTUI_SEP TRTOS_GFX_RGB(80, 90, 120)      // separator line

enum { TRTOS_TRTUI_BOX = 1, TRTOS_TRTUI_LABEL, TRTOS_TRTUI_BUTTON, TRTOS_TRTUI_SEPARATOR, TRTOS_TRTUI_PROGRESS, TRTOS_TRTUI_INPUT };

struct trtos_trtui_widget {
    int kind, horizontal, size;                       // horizontal: box direction. size: label text scale multiple
    int align, stretch;                               // box layout, see trtos_trtui_set_layout
    int hidden, active;
    int scrollbox, sw, sh, off;                       // scroll box (trtos_trtui_scroll): size in units (sw 0 = fit content), scrolled-by pixels
    int stack;                                        // box: children overlap instead of following each other (trtos_trtui_stack)
    int value;                                        // progress bar: percent, 0..100
    int cursor, scroll;                               // text input: cursor (0..length) and the first character shown
    int toggle, checked;                              // a button with toggle set is a checkbox; checked is its state
    struct trtos_trtui_widget *parent, *first, *last, *next;
    int x, y, w, h;                                   // window pixels, valid after a layout
    int cw, ch;                                       // box: size of its content
    char text[TRTOS_TRTUI_TEXT];
    trtos_trtui_click_fn fn;
    void *user;
};

struct trtos_trtui_state {
    struct trtos_gfx_surface surf;                    // what the client area looks like
    int unit, fixed_unit, wm_unit;                    // pixels per font pixel (all sizes are multiples of it); set by the program; the WM's
    uint32_t bg;                                      // window background (colour slot BG)
    uint32_t col[TRTOS_TRTUI_COLOR_COUNT];            // the other colour slots; BG is kept in bg
    trtos_trtui_event_fn hook;                        // for events the toolkit has no case for
    trtos_trtui_resize_fn resize;                     // called after a CONFIGURE that resizes the window
    int window_focused, relayout, dirty0, dirty1;     // dirty0..dirty1: rows to send with the next frame
    struct trtos_trtui_widget *hover, *pressed, *focus;
    struct trtos_trtui_widget *drag;                  // scroll box whose thumb is being dragged
    int drag_dy;                                      // pointer's distance below the thumb's top when the drag began
};
extern struct trtos_trtui_state trtos_trtui_s;

// trtos_trtui_widgets.c
void trtos_trtui_tree_reset(void);                    // empty tree, just the root
void trtos_trtui_layout(void);                        // size and place every widget for the current window
void trtos_trtui_draw_all(void);
void trtos_trtui_redraw(struct trtos_trtui_widget *w);   // one widget (and its focus ring)
int trtos_trtui_visible(const struct trtos_trtui_widget *w);   // not hidden itself and no hidden ancestor
struct trtos_trtui_widget *trtos_trtui_hit(int x, int y);   // the button or text input under a point, or NULL
int trtos_trtui_focusable(const struct trtos_trtui_widget *w);   // a button or a text input
void trtos_trtui_input_key(struct trtos_trtui_widget *input, uint32_t key);   // typing, Backspace, Delete, Left, Right
int trtos_trtui_scroll_press(int x, int y);           // a left press: 1 if it landed on a scroll bar (thumb drag begun, or paged)
void trtos_trtui_scroll_drag(int y);                  // pointer moved to window y while a thumb is dragged
void trtos_trtui_scroll_key(struct trtos_trtui_widget *focus, uint32_t key);   // Up/Down: scroll the box around focus (or the first one)
void trtos_trtui_reveal(struct trtos_trtui_widget *w);   // scroll the boxes around w so that it is in view
void trtos_trtui_input_click(struct trtos_trtui_widget *input, int x);   // put the cursor where a click at window x landed
struct trtos_trtui_widget *trtos_trtui_next_button(struct trtos_trtui_widget *after);   // next focusable (button or input) in tree order, wrapping; NULL if none

// trtos_trtui_core.c
void trtos_trtui_mark(int y0, int y1);                // rows y0..y1-1 changed
void trtos_trtui_apply_unit(void);                    // S.unit from the program's choice or the window size
