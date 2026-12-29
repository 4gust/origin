#include "ui/scrollbar.h"
#include "core/app.h"
#include "core/desktop.h"
#include "ui/gfx.h"
#include "ui/text.h"
#include <math.h>
#include <stdio.h>

#define WHEEL_STEP 150.0f /* layout units per notch */
#define TRACK_W 8.0f
#define THUMB_MIN 64.0f

static struct {
  int on, drag, rtl;
  float x, top, h, thumbY, thumbH; /* on the canvas, offsets applied */
  float total, view, pos;
  float grab; /* where the drag took the thumb, from its top */
  ScrollSet set;
  char label[96];
  float shownPos;
  double movedAt;
} S;

static float clamp_pos(float p) {
  float max = S.total - S.view;
  return p < 0 || max <= 0 ? 0 : p > max ? max : p;
}
static void move(float p, int now) {
  p = clamp_pos(p);
  if (!S.set || p == S.pos)
    return;
  S.pos = p; /* (kept until the page reports again: several wheel notches add up) */
  S.movedAt = app_now();
  S.set(p, now);
}
static float placeX = -1;
void scrollbar_place(float x) {
  placeX = x;
}
void scrollbar_frame(void) {
  S.on = 0;
  placeX = -1;
}
static int over(float x, float y) {
  return S.on && y >= S.top && y < S.top + S.h && x >= S.x - 16 && x < S.x + 24;
}
void scrollbar_add(float top, float h, float total, float view, float pos, ScrollSet set, const char *label) {
  float at = placeX;
  placeX = -1;
  if (!desk_on() || total <= view + 1 || h <= THUMB_MIN) {
    S.drag = 0;
    return;
  }
  S.on = 1;
  S.rtl = app_rtl();
  S.total = total;
  S.view = view;
  S.set = set;
  S.pos = clamp_pos(pos);
  snprintf(S.label, sizeof S.label, "%s", label ? label : "");
  if (fabsf(S.pos - S.shownPos) > 0.5f)
    S.movedAt = app_now();
  S.shownPos = S.pos;
  float x = at >= 0 ? at : S.rtl ? 6 : SB_W - 6 - TRACK_W;
  float th = fmaxf(THUMB_MIN, h * view / total), ty = top + (h - th) * (S.pos / (total - view));
  float sx = x, sy = top, ex = x, ey = top + h;
  gfx_xform_point(&sx, &sy);
  gfx_xform_point(&ex, &ey);
  S.x = sx;
  S.top = sy;
  S.h = ey - sy;
  S.thumbY = sy + (ty - top) * S.h / h;
  S.thumbH = th * S.h / h;
  int hover = S.drag || app_ptr_over(S.rtl ? x : x - 16, top, 30, h);
  float w = hover ? TRACK_W + 4 : TRACK_W, wx = S.rtl ? x : x + TRACK_W - w;
  gfx_rrect(wx, top, w, h, w / 2, WHITE_A(hover ? 34 : 18));
  gfx_rrect(wx, ty, w, th, w / 2, WHITE_A(hover ? 190 : 110));
  double since = app_now() - S.movedAt;
  if (S.label[0] && (hover || since < 1.2)) {
    float a = hover || since < 0.9 ? 1 : (float)((1.2 - since) / 0.3);
    float tw = text_width(S.label, 24, 600, 0), bw = fminf(tw, 420) + 32, bh = 46;
    float bx = S.rtl ? wx + w + 14 : wx - 14 - bw, by = ty + th / 2 - bh / 2;
    by = fmaxf(top, fminf(top + h - bh, by));
    gfx_opacity_push(a);
    gfx_rrect(bx, by, bw, bh, 12, RGBA(30, 30, 34, 235));
    text_draw(S.label, bx + 16, by + (bh - text_line_height(24)) / 2.0f, 24, 600, WHITE_A(235), 0, bw - 32, ALIGN_LEFT);
    gfx_opacity_pop();
  }
}
int scrollbar_wheel(float notches) {
  if (!S.on)
    return 0;
  move(S.pos - notches * WHEEL_STEP, 0);
  return 1;
}
int scrollbar_key(int page, int end) {
  if (!S.on)
    return 0;
  move(end < 0 ? 0 : end > 0 ? S.total : S.pos + page * S.view * 0.85f, 0);
  return 1;
}
static void drag_to(float thumbTop) {
  float room = S.h - S.thumbH;
  if (room > 0)
    move((thumbTop - S.top) / room * (S.total - S.view), 1);
}
int scrollbar_press(float x, float y) {
  if (!over(x, y))
    return 0;
  S.drag = 1;
  if (y >= S.thumbY && y < S.thumbY + S.thumbH)
    S.grab = y - S.thumbY;
  else { /* on the track: the thumb comes to the pointer */
    S.grab = S.thumbH / 2;
    drag_to(y - S.grab);
  }
  return 1;
}
void scrollbar_drag(float y) {
  if (S.drag && S.on) {
    S.thumbY = fmaxf(S.top, fminf(S.top + S.h - S.thumbH, y - S.grab));
    drag_to(y - S.grab);
  }
}
void scrollbar_release(void) {
  S.drag = 0;
}
int scrollbar_dragging(void) {
  return S.drag;
}
