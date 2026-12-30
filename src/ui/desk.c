#include "ui/desk.h"
#include "core/app.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "screens/player.h"
#include "ui/gfx.h"
#include "ui/icon.h"
#include "ui/text.h"
#include <stdio.h>

int desk_over(float x, float y, float w, float h) {
  float x0 = x, y0 = y, x1 = x + w, y1 = y + h;
  gfx_xform_point(&x0, &y0);
  gfx_xform_point(&x1, &y1);
  return app_ptr_over(x0, y0, x1 - x0, y1 - y0);
}
float desk_button_w(const char *icon, const char *label) {
  return text_width(label, 23, 600, 0) + (icon ? 26 + 14 : 0) + 48;
}
void desk_button(float x, float y, float w, const char *icon, const char *label, int primary, int focus) {
  int over = desk_over(x, y, w, DESK_BTN_H), rtl = app_rtl();
  if (primary) {
    gfx_rrect(x, y, w, DESK_BTN_H, 3, ACC | 0xff000000u);
    if (over)
      gfx_rrect(x, y, w, DESK_BTN_H, 3, WHITE_A(40));
  } else {
    if (over)
      gfx_rrect(x, y, w, DESK_BTN_H, 3, WHITE_A(20));
    gfx_ring(x, y, w, DESK_BTN_H, 3, 1.5f, WHITE_A(over ? 120 : 62));
  }
  if (focus)
    gfx_ring(x - 5, y - 5, w + 10, DESK_BTN_H + 10, 5, 2.5f, DESK_PAPER);
  uint32_t c = primary ? DESK_INK : DESK_PAPER;
  float tx = x + 24;
  if (icon) {
    icon_draw(icon, rtl ? x + w - 24 - 26 : tx, y + (DESK_BTN_H - 26) / 2, 26, c);
    tx += 26 + 14;
  }
  text_draw(label, rtl ? x + 24 : tx, y + (DESK_BTN_H - text_line_height(23)) / 2.0f, 23, 600, c, 0, 0, ALIGN_LEFT);
}
void desk_back_act(int a, int b) {
  (void)a;
  (void)b;
  if (player_open() && !app_overlay) { /* over a film, K_BACK would only put the controls away: leave it */
    player_close();
    return;
  }
  app_key(K_BACK, 1, 0);
  app_key(K_BACK, 0, 0);
}
void desk_back(float x, float y, const char *label) {
  const char *s = label ? label : T("Back");
  float w = desk_button_w("ph_back", s), h = 52;
  int over = desk_over(x, y, w, h);
  gfx_rrect(x, y, w, h, 3, RGBA(0x14, 0x12, 0x0e, over ? 255 : 210));
  gfx_ring(x, y, w, h, 3, 1.5f, WHITE_A(over ? 150 : 70));
  icon_draw("ph_back", x + 20, y + (h - 26) / 2, 26, DESK_PAPER);
  text_draw(s, x + 20 + 26 + 12, y + (h - text_line_height(23)) / 2.0f, 23, 600, DESK_PAPER, 0, 0, ALIGN_LEFT);
  hit_act(x, y, w, h, desk_back_act, 0, 0);
}
void desk_kicker(const char *s, float x, float y, uint32_t color) {
  char b[160];
  snprintf(b, sizeof b, "%s", s);
  text_upper(b, sizeof b);
  int rtl = app_rtl();
  text_draw(b, x, y, 19, 700, color, rtl ? 0 : 3.0f, 0, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
}
