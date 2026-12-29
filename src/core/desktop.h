/* The desktop style of a windowed build (Settings > Appearance > Interface style): the sidebar, a denser canvas and
   a base resolution of its own. The TV style is the 10-foot design with the top bar. */
#ifndef SB_DESKTOP_H
#define SB_DESKTOP_H

int desk_on(void); /* a windowed build in the desktop style (the default there) */
void desk_apply(void); /* the canvas from "uiStyle", "deskRes" and "uiScale", as they are now */
void desk_set_dpi(float dpiScale); /* the window's display: 1 at 96 DPI */
float desk_sidebar_w(void); /* wide with words, or narrow with icons when the window is narrow */

#endif
