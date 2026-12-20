covers: `user/trtos_gfx.h` `user/trtos_gfx.c` `user/trtos_font.h` `user/trtos_trtui.h` `user/trtos_trtui_priv.h` `user/trtos_trtui_core.c` `user/trtos_trtui_widgets.c`

# Toolkit: trtos_trtui and trtos_gfx
Two shared libraries in `/lib` (how they are loaded: `docs/userland.md`). A program names them on its link line and finds them at run time; nothing is copied into it. `libtrtos_trtui.so` needs `libtrtos_gfx.so`.

## libtrtos_gfx (`user/trtos_gfx.h`)
The 5x7 font (`user/trtos_font.h`: ASCII 32..126, upper and lower case, digits and punctuation; anything else draws as `?`) and drawing over RGBA pixels: `trtos_gfx_row_fill` / `trtos_gfx_row_text` on one row (the WM composes a screen row at a time) and `trtos_gfx_fill` / `trtos_gfx_text` on a `trtos_gfx_surface`. All clip. `trtos_gfx_text_width` measures.

## libtrtos_trtui (`user/trtos_trtui.h`)
For clients of `trtos_wm`. Build a tree, then `trtos_trtui_run()`:
- `trtos_trtui_open()` reads `CONFIGURE` (so it fails without a WM); `trtos_trtui_root()` is a vertical box filling the window; `trtos_trtui_box`, `_label(text, size)`, `_button(text, fn, user)` add children; `_set_text` changes text.
- Widgets and text live in fixed pools (64 widgets, 63 characters of text): creation returns NULL when full, text is cut. Nothing is allocated.
- Layout (`trtos_trtui_widgets.c`): sizes are multiples of a unit, by default `min(w/160, h/100)` pixels (at least 1; 3 in a 480x300 window). Boxes centre their content; pad and gap are 2 units. `trtos_trtui_set_layout(box, horizontal, align, stretch)` changes that: the direction (also the root's, which is vertical at first), `TRTOS_TRTUI_START` to start at the left/top instead of centring along the direction, and `stretch` to make every child as wide (vertical box) or tall (horizontal box) as the box's inside. `trtos_trtui_preferred_size` reports what the tree needs (content plus padding) at the current unit.
- Shell programs (panel, menu) match the WM's frames: `trtos_trtui_set_unit(trtos_trtui_wm_unit())` (the WM puts its unit in `CONFIGURE`'s c; 0 means it did not say, and `set_unit(0)` goes back to following the window size). `trtos_trtui_set_bg` changes the window background.
- `trtos_trtui_set_hidden` takes a widget out of layout, drawing, hit-testing and Tab order (a hidden box hides its children); `trtos_trtui_set_active` draws a button darker (a selected tab). `trtos_trtui_set_event_hook(fn)` sets a function that gets `(type, a, b, c)` for every WM event before the toolkit (not CONFIGURE or CLOSE); returning 1 means handled and the toolkit skips it. The panel uses it for `TRTOS_WM_EV_WINDOW` (which the toolkit has no case for), the calculator to take keys, Enter included, before the focused button can. Changing widgets from it is fine, they are drawn before the next frame.
- `trtos_trtui_window_size` gives the window's pixel size; `trtos_trtui_set_resize_fn(fn)` sets a function `fn(w, h)` called after a `CONFIGURE` that resizes the window (the size and unit are already taken; the function may set another unit or hide and show widgets; trt-browse recomputes its rows with it). `trtos_trtui_set_focus(button)` moves the focus ring (not to a hidden button; a focused button that gets hidden hands the focus to the first visible one at the next layout).
- Events (`trtos_trtui_core.c`): `MOTION`/`LEAVE` give hover, left button press and release give click (fires when released over the button that was pressed), `FOCUS` shows or hides the focus ring, Tab moves focus between buttons, Enter and space activate the focused one, `CLOSE` or end of file ends `run`.
- Frames: events already waiting are all handled first, then, if the tree changed, everything is laid out and redrawn and the whole window is sent; otherwise only the rows between the first and last changed widget (one `PIXELS` request: header, then pixels). The surface is a static buffer of `TRTOS_WM_MAX_PX` pixels (1.5 MiB) in the library: any window size up to that many pixels, so the same library serves the screen-wide panel and ordinary 480x300 windows.

- Resizing: a new `CONFIGURE` changes the surface size and unit, and the next frame lays out and sends the whole window. Every `PIXELS` request carries the surface width in `c`.

Known limits: no text input (trt-edit has its own editing, see `docs/userland.md`), ASCII-only font, no theming, no scrolling or overlapping widgets.

## Static use
The libraries are plain C: compile `user/trtos_gfx.c` and the `user/trtos_trtui_*.c` files into a program without `-fPIC` and it is one self-contained file. `tools/build.py` does this for `trtos_hello_static`.

## Tests
`tools/test_init.js` drives the hello client over pipes (first frame, focus ring, hover repaint, press, click). `tools/test_boot.py` does it with a real mouse and keyboard inside the WM, including shrinking and regrowing a window by its grip.
