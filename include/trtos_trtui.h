// trtos_trtui: the toolkit for window clients of trtos_wm (protocol in trtos_wm.h). Shared library libtrtos_trtui.so,
// which needs libtrtos_gfx.so. A client builds a tree of widgets, then calls trtos_trtui_run(), which lays it out, draws it,
// sends the pixels to the WM and handles events until the window is closed. Nothing is allocated: widgets and text live in
// fixed pools, so creating one can fail (NULL) and text is cut at TRTOS_TRTUI_TEXT - 1 characters. The window can be any size
// up to TRTOS_WM_MAX_PX pixels (the panel is a screen wide, a normal window at most 480x300).
//
//     trtos_trtui_open();
//     trtos_trtui_label(trtos_trtui_root(), "HELLO", 2);
//     trtos_trtui_button(trtos_trtui_root(), "OK", on_ok, 0);
//     return trtos_trtui_run();
#pragma once
#include "trtos_sys.h"

#define TRTOS_TRTUI_TEXT 64

typedef struct trtos_trtui_widget trtos_trtui_widget;
typedef void (*trtos_trtui_click_fn)(trtos_trtui_widget *button, void *user);

// Wait for the WM's configure event on fd 0 and set up the window. Returns 0, or -1 if there is no WM (so exit 1).
TRTOS_API int trtos_trtui_open(void);
// The widget everything hangs from: a vertical box that fills the window and centres its content.
TRTOS_API trtos_trtui_widget *trtos_trtui_root(void);
// Containers and controls; each is appended to parent (a box). NULL if the pool is full or parent is not a box.
TRTOS_API trtos_trtui_widget *trtos_trtui_box(trtos_trtui_widget *parent, int horizontal);
// size: text scale as a multiple of the window's unit (1 = normal, 2 = double)
TRTOS_API trtos_trtui_widget *trtos_trtui_label(trtos_trtui_widget *parent, const char *text, int size);
TRTOS_API trtos_trtui_widget *trtos_trtui_button(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user);
// A checkbox: a button (focus, Tab, Enter and space, click) with a square in front of its text that each activation toggles
// before fn is called; read the new state in fn with trtos_trtui_get_checked. fn may be NULL. set_checked does not call fn.
TRTOS_API trtos_trtui_widget *trtos_trtui_checkbox(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user);
TRTOS_API int trtos_trtui_get_checked(const trtos_trtui_widget *w);
TRTOS_API void trtos_trtui_set_checked(trtos_trtui_widget *w, int checked);
// A stack: a box whose children overlap instead of following each other, each drawn over the ones created before it (later
// children are on top, and get clicks first). The stack is as big as its biggest child; by default a child is centred in it,
// TRTOS_TRTUI_START (set_layout) puts it at the top left, and stretch makes it fill the stack's inside. Hide the top child to
// uncover the one below: a dialog over a form, a tab page, a menu over content. NULL if the pool is full or parent is not a box.
TRTOS_API trtos_trtui_widget *trtos_trtui_stack(trtos_trtui_widget *parent);
// A vertical scroll box: a window onto a taller column of children (add them to it like to any box), w_units by h_units big
// (w_units 0: as wide as its content plus the bar). Children are laid out top to bottom, centred or (set_layout) START / stretch
// across, and clipped to the box. A bar on its right edge shows the position: drag its thumb, or click above or below it to move by
// most of a page. Up and Down move the box that holds the focused widget (or the first scroll box when nothing in one has the
// focus), and Tab or set_focus scrolls a focused widget into view. Scroll boxes cannot be nested (NULL).
TRTOS_API trtos_trtui_widget *trtos_trtui_scroll(trtos_trtui_widget *parent, int w_units, int h_units);
// How far a scroll box is scrolled, in pixels from its top (0 = at the top); set clamps to what the content allows.
TRTOS_API int trtos_trtui_get_scroll(const trtos_trtui_widget *box);
TRTOS_API void trtos_trtui_set_scroll(trtos_trtui_widget *box, int pixels);
// A one-line text input, 40 units wide (as wide as the box when it stretches). It takes focus like a button; when focused, ASCII
// characters are inserted at the cursor, Backspace and Delete erase, Left and Right move the cursor, a click puts the cursor under
// the pointer, and Enter calls fn (which may be NULL; read the text with trtos_trtui_get_text). The text is cut at TRTOS_TRTUI_TEXT - 1
// characters and scrolls sideways when it is wider than the field. trtos_trtui_set_text replaces it and puts the cursor at the end.
TRTOS_API trtos_trtui_widget *trtos_trtui_input(trtos_trtui_widget *parent, const char *text, trtos_trtui_click_fn fn, void *user);
TRTOS_API const char *trtos_trtui_get_text(const trtos_trtui_widget *w);   // a label's, button's or input's text; "" for anything else
// A thin line across the box it is in (the whole inside of the box, whatever the box's stretch), to group controls.
TRTOS_API trtos_trtui_widget *trtos_trtui_separator(trtos_trtui_widget *parent);
// A progress bar showing percent (0..100, clamped); 40 units wide and 3 high, or as wide as the box when it stretches.
TRTOS_API trtos_trtui_widget *trtos_trtui_progress(trtos_trtui_widget *parent, int percent);
TRTOS_API void trtos_trtui_set_progress(trtos_trtui_widget *w, int percent);
// Change a label's, button's or input's text; the window is laid out again before the next frame is sent.
TRTOS_API void trtos_trtui_set_text(trtos_trtui_widget *w, const char *text);

// Box layout. By default a box centres its children both ways and sizes each to its content; the root is vertical.
#define TRTOS_TRTUI_CENTER 0
#define TRTOS_TRTUI_START 1       // children start at the left (horizontal box) or top (vertical box) instead of centring
// horizontal: direction of the box (also for the root). align: TRTOS_TRTUI_CENTER or _START, along that direction.
// stretch: children are made as wide as the box's inside (vertical box) or as tall (horizontal box), so a column of
// buttons gets one width.
TRTOS_API void trtos_trtui_set_layout(trtos_trtui_widget *box, int horizontal, int align, int stretch);
// What the tree needs (content plus padding) at the current unit, e.g. to ask the WM for a window of that size.
TRTOS_API void trtos_trtui_preferred_size(int *w, int *h);

// A hidden widget takes no space, is not drawn and cannot be clicked or reached with Tab (a hidden box hides its children).
// An active button is drawn in a darker colour, for "this one is selected" (a tab).
TRTOS_API void trtos_trtui_set_hidden(trtos_trtui_widget *w, int hidden);
TRTOS_API void trtos_trtui_set_active(trtos_trtui_widget *w, int active);

// An event hook sees every WM event (type, a, b, c as in trtos_wm.h) before the toolkit does, except CONFIGURE and CLOSE. Return 1
// to say it was handled and the toolkit should ignore it, 0 to let the toolkit have it. For key presses a program wants for itself
// (Enter in a calculator), and for events the toolkit has no case for (the panel's TRTOS_WM_EV_WINDOW). Changing widgets from the
// hook is fine; they are drawn before the next frame.
typedef int (*trtos_trtui_event_fn)(uint32_t type, uint32_t a, uint32_t b, uint32_t c);
TRTOS_API void trtos_trtui_set_event_hook(trtos_trtui_event_fn fn);

// The window's size in pixels, and a function called after the WM resizes the window (not for the first CONFIGURE, which
// trtos_trtui_open handles). The toolkit has already taken the new size and unit; the function can change the tree (it is laid
// out again before the next frame) and, say, set another unit or hide rows that no longer fit.
typedef void (*trtos_trtui_resize_fn)(int w, int h);
TRTOS_API void trtos_trtui_window_size(int *w, int *h);
TRTOS_API void trtos_trtui_set_resize_fn(trtos_trtui_resize_fn fn);
// Move the focus ring to a button or text input (not to a hidden one). Tab and clicks move it too.
TRTOS_API void trtos_trtui_set_focus(trtos_trtui_widget *w);

// Look. The unit is the pixel size of one font pixel; every size is a multiple of it. By default it follows the window size,
// which suits ordinary windows; shell programs (panel, menu) use the WM's own unit so they match each other.
TRTOS_API int trtos_trtui_wm_unit(void);                 // the WM's UI unit, or 0 if the WM did not say
TRTOS_API void trtos_trtui_set_unit(int unit);           // fixes the unit; 0 goes back to following the window size
TRTOS_API void trtos_trtui_set_bg(uint32_t color);       // window background (TRTOS_GFX_RGB); same as set_color(TRTOS_TRTUI_COLOR_BG, color)
// Colours (TRTOS_GFX_RGB). Each slot has a default; open() restores them all, and set_color changes one for the whole window
// (it is redrawn before the next frame). Unknown slots are ignored.
enum {
    TRTOS_TRTUI_COLOR_BG,           // window background, and behind labels
    TRTOS_TRTUI_COLOR_TEXT,         // label and button text, checkbox mark
    TRTOS_TRTUI_COLOR_BUTTON,       // button face, checkbox frame
    TRTOS_TRTUI_COLOR_BUTTON_HOT,   // under the pointer; also the progress bar's filled part
    TRTOS_TRTUI_COLOR_BUTTON_DOWN,  // while pressed
    TRTOS_TRTUI_COLOR_BUTTON_ACTIVE,// an active button (a selected tab)
    TRTOS_TRTUI_COLOR_RING,         // the focus ring
    TRTOS_TRTUI_COLOR_TRACK,        // progress bar background, inside of a checkbox
    TRTOS_TRTUI_COLOR_SEPARATOR,    // separator line
    TRTOS_TRTUI_COLOR_COUNT
};
TRTOS_API void trtos_trtui_set_color(int slot, uint32_t color);
// Draw and handle events until the WM closes the window (or goes away). Returns the exit status for the program.
TRTOS_API int trtos_trtui_run(void);
