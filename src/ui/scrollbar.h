/* A desktop's page scrollbar. A page reports its scroll range while it draws; the mouse wheel, the thumb and the
   PageUp / PageDown / Home / End keys then move it through the page's own callback. One per frame. */
#ifndef SB_SCROLLBAR_H
#define SB_SCROLLBAR_H

/* pos 0..total-view; now: 1 = jump (a drag), 0 = glide (the wheel, a key) */
typedef void (*ScrollSet)(float pos, int now);

void scrollbar_frame(void); /* a new frame: the pages report again */
/* the next scrollbar's track at x (canvas), not at the canvas's edge */
void scrollbar_place(float x);
/* in a page's draw: the track from top to top+h at the canvas's right edge (left in RTL), for total units of content
   of which view show, at pos; label (NULL: none) beside the thumb while it moves */
void scrollbar_add(float top, float h, float total, float view, float pos, ScrollSet set, const char *label);
int scrollbar_wheel(float notches); /* + = up, as SDL's wheel; 0 when there is nothing to scroll */
int scrollbar_key(int page, int end); /* page: -1 PageUp, 1 PageDown; end: -1 Home, 1 End */
int scrollbar_press(float x, float y); /* 1: the press took the thumb or the track */
void scrollbar_drag(float y);
void scrollbar_release(void);
int scrollbar_dragging(void);

#endif
