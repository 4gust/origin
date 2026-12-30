#include "core/desktop.h"
#include "core/form.h"
#include "core/store.h"
#include "ui/gfx.h"
#include <stdlib.h>
#include <string.h>

static float dpi = 1;

int desk_on(void) {
#if SB_WINDOWED
  return !form_touch() && strcmp(store_get("uiStyle", "desktop"), "tv") != 0;
#else
  return 0;
#endif
}
void desk_apply(void) {
#if SB_WINDOWED
  int pct = atoi(store_get("uiScale", "100"));
  gfx_set_skin(desk_on());
  if (desk_on())
    gfx_set_desktop((float)atoi(store_get("deskRes", "0")), dpi, (pct >= 50 && pct <= 150 ? pct : 100) / 100.0f);
  else
    gfx_set_desktop(-1, 1, 1);
#endif
}
void desk_set_dpi(float d) {
  dpi = d > 0 ? d : 1;
  desk_apply();
}
float desk_sidebar_w(void) {
  return gfx_full_w() >= 1400 ? 248.0f : 104.0f;
}
