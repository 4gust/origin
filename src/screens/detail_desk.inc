/* The title page in the desktop style (included by detail.c, over its data and actions): a printed programme rather
   than a wallpaper. The words on the page's own ink with the still framed beside them, every action named, the seasons
   in a list that drops down, and the episodes as a column that the wheel scrolls without choosing anything. */

#define DK_ROW 224.0f /* an episode */
#define DK_TW 320.0f
#define DK_TH 180.0f
#define DK_DD_ROW 52.0f

static struct {
  Tween y, ddY;
  int dd, ddSel; /* the seasons dropped down, the one highlighted there */
  int kbd, follow; /* a key moves the focus: its ring shows and the page keeps it in view */
  float focusY, focusH, total;
  unsigned gen;
  char still[512];
  unsigned stillVer;
} DK;

static float dk_view(void) {
  return SB_H;
}
static void dk_scroll_to(float pos, int now) {
  if (now)
    tween_set(&DK.y, pos);
  else
    tween_to(&DK.y, pos, 0.18f, EASE_OUT);
}
static void dk_bound(void) {
  float end = DK.total - dk_view();
  if (DK.y.to > end)
    tween_to(&DK.y, end > 0 ? end : 0, 0.18f, EASE_OUT);
}
static void dk_dd_scroll(float pos, int now) {
  if (now)
    tween_set(&DK.ddY, pos);
  else
    tween_to(&DK.ddY, pos, 0.16f, EASE_OUT);
}
static void dk_tick(float dt) {
  tween_tick(&DK.y, dt);
  tween_tick(&DK.ddY, dt);
}
static void dk_reset(void) {
  tween_set(&DK.y, 0);
  tween_set(&DK.ddY, 0);
  DK.dd = DK.kbd = DK.follow = 0;
  DK.gen = D.gen;
}
static void dk_choose_season(int i) {
  DK.dd = 0;
  if (i < 0 || i >= D.nseasons || i == D.seasonIdx)
    return;
  flush_season();
  D.seasonIdx = i;
  build_eps();
  D.epIdx = 0;
}

/* ---- the pointer ---- */
static void dk_btn_focus(int i, int b) {
  (void)b;
  topnav_leave();
  D.zone = 0;
  D.btnIdx = i;
}
static void dk_btn_act(int i, int b) {
  (void)b;
  DK.kbd = 0;
  D.zone = 0;
  D.btnIdx = i;
  if (i < D.nbtn)
    btn_act(D.btn[i].kind);
}
static void dk_sources(int a, int b) {
  (void)a;
  (void)b;
  char vid[80];
  if (is_live() || !play_target(vid, sizeof vid))
    snprintf(vid, sizeof vid, "%s", film_vid());
  detail_open_streams(vid);
}
static void dk_ep_focus(int i, int b) {
  (void)b;
  topnav_leave();
  D.zone = 2;
  D.epIdx = i;
}
static void dk_ep_act(int i, int b) {
  (void)b;
  DK.kbd = 0;
  D.zone = 2;
  D.epIdx = i;
  const Item *it = focused();
  if (it) {
    Item c = *it;
    open_ep(&c);
  }
}
static void dk_ep_sources(int i, int b) {
  (void)b;
  if (i >= D.neps)
    return;
  D.zone = 2;
  D.epIdx = i;
  const char *v = js_str(D.eps[i], "id", "");
  if (unreleased(D.eps[i]))
    not_aired(v);
  else
    detail_open_streams(v);
}
static void dk_ep_seen(int i, int b) {
  (void)b;
  D.zone = 2;
  D.epIdx = i;
  const Item *fi = focused();
  if (!fi)
    return;
  Item it = *fi;
  sound_play(SND_TOGGLE);
  lib_toggle_watched(&it, js_arr(D.meta, "videos"));
  app_refresh_boards();
  detail_refresh_watched();
}
static void dk_dd_open(int a, int b) {
  (void)a;
  (void)b;
  DK.dd = !DK.dd;
  DK.kbd = 0;
  D.zone = 1;
  DK.ddSel = D.seasonIdx;
  float at = D.seasonIdx * DK_DD_ROW - 3 * DK_DD_ROW;
  tween_set(&DK.ddY, at > 0 ? at : 0);
}
static void dk_dd_close(int a, int b) {
  (void)a;
  (void)b;
  DK.dd = 0;
}
static void dk_dd_focus(int i, int b) {
  (void)b;
  DK.ddSel = i;
}
static void dk_dd_act(int i, int b) {
  (void)b;
  dk_choose_season(i);
}
static void dk_ppl_focus(int i, int b) {
  (void)b;
  D.zone = 3;
  D.pIdx = i;
}
static void dk_ppl_act(int i, int b) {
  (void)b;
  D.zone = 3;
  D.pIdx = i;
  ppl_open();
}

/* ---- keys ---- */
static void dk_dd_show(int i) { /* the highlighted season kept in the list's window */
  float top = i * DK_DD_ROW, view = DK_DD_ROW * 8;
  if (top < DK.ddY.to)
    tween_to(&DK.ddY, top, 0.14f, EASE_OUT);
  else if (top + DK_DD_ROW > DK.ddY.to + view)
    tween_to(&DK.ddY, top + DK_DD_ROW - view, 0.14f, EASE_OUT);
}
static int dk_key(int k) {
  if (DK.dd) {
    if (k == K_UP && DK.ddSel > 0)
      dk_dd_show(--DK.ddSel);
    else if (k == K_DOWN && DK.ddSel < D.nseasons - 1)
      dk_dd_show(++DK.ddSel);
    else if (k == K_OK)
      dk_choose_season(DK.ddSel);
    else if (k == K_BACK || k == K_LEFT)
      DK.dd = 0;
    return 1;
  }
  if (k == K_BACK)
    return 0;
  if (k < K_LEFT || k > K_OK)
    return key_in(k);
  int series = is_series() && D.nseasons;
  if (!DK.kbd) { /* the first key shows where the focus is */
    DK.kbd = 1;
    DK.follow = 1;
    if (k != K_OK)
      return 1;
  }
  DK.follow = 1;
  if (D.zone == 0) {
    if (k == K_RIGHT && D.btnIdx < D.nbtn - 1)
      D.btnIdx++;
    else if (k == K_LEFT && D.btnIdx > 0)
      D.btnIdx--;
    else if (k == K_LEFT)
      topnav_focus();
    else if (k == K_UP && D.nppl)
      D.zone = 3;
    else if (k == K_DOWN && series)
      D.zone = 1;
    else if (k == K_DOWN)
      dk_scroll_to(DK.y.to + 300, 0), dk_bound(), DK.follow = 0;
    else if (k == K_UP)
      dk_scroll_to(0, 0), DK.follow = 0;
    else if (k == K_OK)
      return key_in(k);
  } else if (D.zone == 3) {
    if (k == K_RIGHT && D.pIdx < D.nppl - 1)
      D.pIdx++;
    else if (k == K_LEFT && D.pIdx > 0)
      D.pIdx--;
    else if (k == K_DOWN)
      D.zone = 0;
    else if (k == K_OK)
      ppl_open();
  } else if (D.zone == 1) {
    if (k == K_OK)
      dk_dd_open(0, 0), DK.kbd = 1;
    else if (k == K_UP)
      D.zone = 0;
    else if (k == K_DOWN && D.neps) {
      D.zone = 2;
      D.epIdx = 0;
    } else if (k == K_LEFT)
      dk_choose_season(D.seasonIdx - 1);
    else if (k == K_RIGHT)
      dk_choose_season(D.seasonIdx + 1);
  } else {
    if (k == K_UP && D.epIdx > 0)
      D.epIdx--;
    else if (k == K_UP)
      D.zone = 1;
    else if (k == K_DOWN && D.epIdx < D.neps - 1)
      D.epIdx++;
    else if (k == K_OK)
      return key_in(k);
  }
  return 1;
}

/* ---- drawing ---- */
static float dk_x(float x, float w) { /* mirrored for right-to-left */
  return app_rtl() ? SB_W - x - w : x;
}
static float dk_text(const char *s, float x, float y, float w, int px, int wt, uint32_t c) {
  int rtl = app_rtl();
  return text_draw(s, rtl ? SB_W - x : x, y, px, wt, c, 0, w, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
}
static int dk_wrap(const char *s, float x, float y, float w, int lines, int px, int wt, uint32_t c, float lh) {
  int rtl = app_rtl();
  return text_draw_wrapped(s, rtl ? SB_W - x : x, y, w, lines, px, wt, c, 0, rtl ? ALIGN_RIGHT : ALIGN_LEFT, lh);
}
static void dk_rule(float x, float y, float w) {
  gfx_rect(dk_x(x, w), y, w, 1, WHITE_A(36));
}
static int dk_in_list(const char *name, const char *key) { /* the name is one of meta's directors, or writers */
  const cJSON *a = cJSON_GetObjectItem(D.meta, key), *e;
  if (cJSON_IsString(a))
    return strstr(a->valuestring, name) != NULL;
  cJSON_ArrayForEach(e, a) {
    if (cJSON_IsString(e) && !strcmp(e->valuestring, name))
      return 1;
  }
  return 0;
}
/* the credits: a capitals label, then the names, each a way to their films; returns the y under them */
static float dk_credits(float x, float y, float w, float sy) {
  static const char *LB[3] = { "Directed by", "Written by", "Cast" };
  for (int g = 0; g < 3; g++) {
    float cx = x + 190, cy = y;
    int any = 0;
    for (int i = 0; i < D.nppl; i++) {
      int role = dk_in_list(D.ppl[i].name, "director") ? 0 : dk_in_list(D.ppl[i].name, "writer") ? 1 : 2;
      if (role != g)
        continue;
      if (!any++)
        desk_kicker(T(LB[g]), app_rtl() ? SB_W - x : x, y + 8, WHITE_A(120));
      float nw = text_width(D.ppl[i].name, 23, 500, 0);
      if (cx + nw > x + w && cx > x + 190) {
        cx = x + 190;
        cy += 40;
      }
      float nx = dk_x(cx, nw);
      int over = desk_over(nx, cy - 4, nw, 38), f = DK.kbd && D.zone == 3 && D.pIdx == i;
      hit_add(nx, cy - 4, nw, 38, dk_ppl_focus, dk_ppl_act, i, 0);
      text_draw(D.ppl[i].name, nx, cy, 23, 500, over || f ? RGB(0xee, 0xe6, 0xd8) : WHITE_A(200), 0, 0, ALIGN_LEFT);
      gfx_rect(nx, cy + text_line_height(23) + 2, nw, 1.5f, over || f ? ACC | 0xff000000u : WHITE_A(60));
      if (f) {
        DK.focusY = cy + sy;
        DK.focusH = 40;
      }
      cx += nw + 28;
    }
    if (any)
      y = cy + 48;
  }
  return y;
}
static void dk_label(int kind, char *out, size_t cap, const char **icon) {
  dc_check();
  *icon = DC.btnIcon[kind];
  snprintf(out, cap, "%s", DC.btnLbl[kind]);
  if (kind == B_LIB && !live_page())
    snprintf(out, cap, "%s", T(lib_has(ID()) ? "In Library" : "Add to Library"));
  else if (kind == B_PLAY && is_series()) {
    char vid[80];
    long se, ep;
    int kind;
    if (play_target(vid, sizeof vid) && (kind = epid_read(vid, &se, &ep)) != EPID_NONE) {
      size_t l = strlen(out);
      if (kind == EPID_ANIME)
        snprintf(out + l, cap - l, "  E%ld", ep);
      else
        snprintf(out + l, cap - l, "  S%ld \xc2\xb7 E%ld", se, ep);
    }
  }
}
/* the actions, named, wrapping; returns the y under them */
static float dk_actions(float x, float y, float w, float sy) {
  float cx = x;
  for (int i = 0; i <= D.nbtn; i++) {
    int src = i == 1 && !is_live(); /* a Sources button right after Play: every stream, without the right button */
    if (src) {
      const char *lb = T("Sources");
      float bw = desk_button_w("p_src", lb);
      if (cx + bw > x + w) {
        cx = x;
        y += DESK_BTN_H + 16;
      }
      desk_button(dk_x(cx, bw), y, bw, "p_src", lb, 0, 0);
      hit_act(dk_x(cx, bw), y, bw, DESK_BTN_H, dk_sources, 0, 0);
      cx += bw + 14;
    }
    if (i == D.nbtn)
      break;
    const char *icon;
    char lb[96];
    dk_label(D.btn[i].kind, lb, sizeof lb, &icon);
    float bw = desk_button_w(icon, lb);
    if (D.btn[i].kind == B_PLAY)
      bw = fmaxf(bw, 240);
    if (cx + bw > x + w && cx > x) {
      cx = x;
      y += DESK_BTN_H + 16;
    }
    float bx = dk_x(cx, bw);
    int f = DK.kbd && D.zone == 0 && D.btnIdx == i;
    desk_button(bx, y, bw, icon, lb, D.btn[i].kind == B_PLAY, f);
    hit_add(bx, y, bw, DESK_BTN_H, dk_btn_focus, dk_btn_act, i, 0);
    if (f) {
      a11y_focus(lb);
      DK.focusY = y + sy;
      DK.focusH = DESK_BTN_H;
    }
    cx += bw + 14;
  }
  return y + DESK_BTN_H;
}
static void dk_episode(int i, float x, float y, float w, float sy) {
  const EpRec *r = ep_rec(i);
  if (!r)
    return;
  int f = DK.kbd && D.zone == 2 && D.epIdx == i, over = !DK.dd && desk_over(dk_x(x, w), y, w, DK_ROW);
  if (f) {
    DK.focusY = y + sy;
    DK.focusH = DK_ROW;
    a11y_focus(r->title);
  }
  if (over || f)
    gfx_rect(dk_x(x, w), y + 1, w, DK_ROW - 1, WHITE_A(f ? 20 : 12));
  if (f)
    gfx_rect(dk_x(x, 4), y + 1, 4, DK_ROW - 1, ACC | 0xff000000u);
  hit_add(dk_x(x, w), y, w, DK_ROW, dk_ep_focus, dk_ep_act, i, 0);
  float tx = x + 20, ty = y + (DK_ROW - DK_TH) / 2;
  float ix = dk_x(tx, DK_TW);
  GLuint t = r->src[0] ? img_get_shaped(r->src, (int)DK_TW, (int)DK_TH, 3, 1) : 0;
  if (!t && (!r->src[0] || img_shaped_failed(r->src, (int)DK_TW, (int)DK_TH, 3, 1))) {
    GLuint bt = DC.fb[0] ? img_get_shaped(DC.fb, (int)DK_TW, (int)DK_TH, 3, 1) : 0;
    ph_surface(ix, ty, DK_TW, DK_TH, 3);
    if (bt)
      gfx_image(bt, ix, ty, DK_TW, DK_TH, 3, WHITE_A(90), 0, 0, 1, 1);
  } else
    ph_picture(t, ix, ty, DK_TW, DK_TH, 3, WHITE_A(255));
  if (r->res && D.resPct > 0.01f && D.resPct < 0.97f) {
    gfx_rect(ix + 12, ty + DK_TH - 16, DK_TW - 24, 4, BLACK_A(160));
    gfx_rect(ix + 12, ty + DK_TH - 16, (DK_TW - 24) * D.resPct, 4, ACC | 0xff000000u);
  }
  float cx = tx + DK_TW + 36, cw = w - (cx - x) - 230;
  if (cw > 1100)
    cw = 1100;
  dk_text(r->title, cx, y + 28, cw, 30, 600, WHITE_A(245));
  float yy = y + 28 + text_line_height(30) + 8;
  char info[200];
  snprintf(info, sizeof info, "%s%s%s", r->unrel ? r->tag : r->info,
           r->w && !r->unrel && r->info[0] ? "  \xc2\xb7  " : "", r->w && !r->unrel ? T("Watched") : "");
  if (info[0]) {
    dk_text(info, cx, yy, cw, 20, 600, r->w || r->unrel ? ACC | 0xff000000u : WHITE_A(130));
    yy += text_line_height(20) + 10;
  }
  if (*r->ov)
    dk_wrap(r->ov, cx, yy, cw, 3, 22, 400, WHITE_A(190), 32);
  if (over || f) { /* what else to do with it, named */
    const char *s1 = T("Sources"), *s2 = T(r->w ? "Unwatched" : "Watched");
    float w1 = desk_button_w("p_src", s1), w2 = desk_button_w(r->w ? "eyeOff" : "eye", s2), bw = fmaxf(w1, w2);
    float bx = dk_x(x + w - bw - 16, bw);
    if (!r->unrel) {
      desk_button(bx, y + 40, bw, "p_src", s1, 0, 0);
      hit_act(bx, y + 40, bw, DESK_BTN_H, dk_ep_sources, i, 0);
      desk_button(bx, y + 40 + DESK_BTN_H + 16, bw, r->w ? "eyeOff" : "eye", s2, 0, 0);
      hit_act(bx, y + 40 + DESK_BTN_H + 16, bw, DESK_BTN_H, dk_ep_seen, i, 0);
    }
  }
  dk_rule(x, y + DK_ROW, w);
}
static void dk_dropdown(float x, float y, float w) { /* the seasons, under their button, over the page */
  hit_act(0, 0, SB_W, SB_H, dk_dd_close, 0, 0);
  int n = D.nseasons < 8 ? D.nseasons : 8;
  float h = n * DK_DD_ROW + 12;
  if (y + h > SB_H - 16)
    y = fmaxf(16, SB_H - 16 - h);
  hit_shield(x, y, w, h);
  gfx_rrect(x, y, w, h, 3, RGB(0x1e, 0x1b, 0x16));
  gfx_ring(x, y, w, h, 3, 1.5f, WHITE_A(70));
  float view = n * DK_DD_ROW;
  gfx_clip_push(x, y + 6, w, view);
  for (int i = 0; i < D.nseasons; i++) {
    float ry = y + 6 + i * DK_DD_ROW - DK.ddY.v;
    if (ry + DK_DD_ROW < y || ry > y + h)
      continue;
    int over = desk_over(x, ry, w, DK_DD_ROW), f = DK.kbd && DK.ddSel == i, cur = i == D.seasonIdx;
    if (over || f)
      gfx_rect(x + 6, ry, w - 12, DK_DD_ROW, WHITE_A(22));
    if (cur)
      gfx_rect(dk_x(x, w) == x ? x + 6 : x + w - 10, ry + 12, 4, DK_DD_ROW - 24, ACC | 0xff000000u);
    char ct[12];
    snprintf(ct, sizeof ct, "%d", D.seasons[i].neps);
    text_draw(DC.sLbl[i], x + 26, ry + (DK_DD_ROW - text_line_height(23)) / 2, 23, cur ? 700 : 500,
              cur ? WHITE_A(255) : WHITE_A(210), 0, w - 110, ALIGN_LEFT);
    text_draw(ct, x + w - 26, ry + (DK_DD_ROW - text_line_height(20)) / 2, 20, 500, WHITE_A(110), 0, 0, ALIGN_RIGHT);
    hit_add(x, ry, w, DK_DD_ROW, dk_dd_focus, dk_dd_act, i, 0);
  }
  gfx_clip_pop();
  scrollbar_frame(); /* (the wheel scrolls this list while it is out) */
  scrollbar_place(x + w - 12);
  scrollbar_add(y + 6, view, D.nseasons * DK_DD_ROW, view, DK.ddY.to, dk_dd_scroll, NULL);
}
static void dk_draw(void) {
  if (DK.gen != D.gen)
    dk_reset();
  dc_check();
  int rtl = app_rtl();
  float PK = revpanel_page_k();
  int pageHits = hit_count();
  if (PK > 0.001f) {
    gfx_opacity_push(1 - PK);
    gfx_offset_push(0, -220 * PK);
  }
  float CW = fminf(SB_W - 128, 1720), X0 = (SB_W - CW) / 2;
  float SW = fminf(CW * 0.40f, 680), SH = SW * 9 / 16, LW = CW - SW - 72;
  float sy = -DK.y.v;
  gfx_offset_push(0, sy);
  float top = 128, y = top;

  /* the still, framed */
  if (DK.stillVer != D.ver) {
    DK.stillVer = D.ver;
    Item it = meta_item();
    char b[512];
    const char *bu = it.background[0] ? sb_bg_mid(&it, b, sizeof b) : sb_poster_of(&it, b, sizeof b);
    snprintf(DK.still, sizeof DK.still, "%s", bu ? bu : "");
  }
  float still = 0;
  if (!(D.hide & H_POSTER) && DK.still[0]) {
    float px = dk_x(X0 + CW - SW, SW);
    GLuint t = img_get_shaped(DK.still, (int)SW, (int)SH, 3, 1);
    ph_picture(t, px, top, SW, SH, 3, WHITE_A(255));
    gfx_ring(px - 10, top - 10, SW + 20, SH + 20, 3, 1, WHITE_A(48));
    still = top + SH + 10;
  } else
    LW = fminf(CW, 1200);

  /* the words */
  char k[240];
  size_t l = 0;
  l += snprintf(k, sizeof k, "%s", T(is_series() ? "Series" : "Movie"));
  {
    const cJSON *g;
    int n = 0;
    cJSON_ArrayForEach(g, js_arr(D.meta, "genres")) {
      if (n++ >= 3 || !cJSON_IsString(g) || l >= sizeof k - 40)
        break;
      l += snprintf(k + l, sizeof k - l, "  /  %s", T(g->valuestring));
    }
  }
  desk_kicker(k, rtl ? SB_W - X0 : X0, y, ACC | 0xff000000u);
  y += text_line_height(19) + 14;
  int nl = dk_wrap(DC.name, X0, y, LW, 3, 62, 700, WHITE_A(250), 74);
  y += (nl > 0 ? nl : 1) * 74 + 12;
  {
    char m[400] = "";
    const char *parts[4] = { "", "", "", "" };
    char rt[32] = "", ir[32] = "";
    parts[0] = js_str(D.meta, "releaseInfo", js_str(D.meta, "year", ""));
    int mn = sb_runtime_min(js_str(D.meta, "runtime", ""));
    if (mn)
      sb_fmt_runtime(mn, rt, sizeof rt);
    parts[1] = rt;
    const cJSON *n = cJSON_GetObjectItemCaseSensitive(D.meta, "imdbRating");
    if (cJSON_IsNumber(n) && n->valuedouble > 0)
      snprintf(ir, sizeof ir, "IMDb %.1f", n->valuedouble);
    else if (cJSON_IsString(n) && *n->valuestring)
      snprintf(ir, sizeof ir, "IMDb %s", n->valuestring);
    parts[2] = ir;
    parts[3] = (D.hide & H_FACTS) ? "" : D.facts[1];
    for (int i = 0; i < 4; i++)
      if (parts[i][0]) {
        size_t ml = strlen(m);
        snprintf(m + ml, sizeof m - ml, "%s%s", ml ? "   \xc2\xb7   " : "", parts[i]);
      }
    if (m[0]) {
      dk_text(m, X0, y, LW, 23, 500, WHITE_A(170));
      y += text_line_height(23) + 8;
    }
    if (D.nfacts && D.facts[0][0]) {
      dk_text(D.facts[0], X0, y, LW, 22, 600, ACC | 0xff000000u);
      y += text_line_height(22) + 8;
    }
  }
  y += 16;
  gfx_rect(dk_x(X0, 56), y, 56, 2, ACC | 0xff000000u);
  y += 28;
  if (DC.desc && *DC.desc) {
    float dw = fminf(LW, 1040);
    int dn = dk_wrap(DC.desc, X0, y, dw, 10, 26, 400, WHITE_A(220), 41);
    y += dn * 41 + 30;
  }
  if (D.nppl && !(D.hide & H_PEOPLE))
    y = dk_credits(X0, y, LW, sy);
  y = fmaxf(y, still) + 28;
  y = dk_actions(X0, y, CW, sy);

  float ddX = 0, ddY = 0, ddW = 300;
  if (is_series() && D.nseasons) {
    y += 56;
    dk_rule(X0, y, CW);
    y += 36;
    const char *eh = T("Episodes");
    float ew = dk_text(eh, X0, y, CW, 40, 700, WHITE_A(248));
    char n[12];
    snprintf(n, sizeof n, "%d", D.neps);
    dk_text(n, X0 + ew + 16, y + 14, 200, 22, 500, WHITE_A(120));
    /* the season, as a drop-down */
    const char *sl = DC.sLbl[D.seasonIdx < D.nseasons ? D.seasonIdx : 0];
    ddX = dk_x(X0 + CW - ddW, ddW);
    int f = DK.kbd && D.zone == 1, over = desk_over(ddX, y - 4, ddW, DESK_BTN_H);
    gfx_rrect(ddX, y - 4, ddW, DESK_BTN_H, 3, WHITE_A(over || DK.dd ? 26 : 10));
    gfx_ring(ddX, y - 4, ddW, DESK_BTN_H, 3, 1.5f, WHITE_A(over || DK.dd ? 130 : 70));
    if (f)
      gfx_ring(ddX - 5, y - 9, ddW + 10, DESK_BTN_H + 10, 5, 2.5f, RGB(0xee, 0xe6, 0xd8));
    text_draw(sl, ddX + 22, y - 4 + (DESK_BTN_H - text_line_height(23)) / 2, 23, 600, WHITE_A(245), 0, ddW - 80,
              ALIGN_LEFT);
    icon_draw("ph_down", ddX + ddW - 46, y - 4 + 18, 24, WHITE_A(200));
    hit_act(ddX, y - 4, ddW, DESK_BTN_H, dk_dd_open, 0, 0);
    if (f) {
      DK.focusY = y - 4 + sy;
      DK.focusH = DESK_BTN_H;
    }
    ddY = y - 4 + DESK_BTN_H + 6 + sy;
    y += DESK_BTN_H + 24;
    dk_rule(X0, y, CW);
    for (int i = 0; i < D.neps; i++) {
      float ry = y + i * DK_ROW;
      if (ry + sy < SB_H && ry + DK_ROW + sy > 0)
        dk_episode(i, X0, ry, CW, sy);
      else if (DK.kbd && D.zone == 2 && D.epIdx == i) {
        DK.focusY = ry + sy;
        DK.focusH = DK_ROW;
      }
    }
    y += D.neps * DK_ROW;
  }
  gfx_offset_pop();
  DK.total = y + 80;
  /* the page follows the keys' focus */
  if (DK.follow) {
    DK.follow = 0;
    float top0 = DK.focusY + DK.y.v; /* in page units */
    float want = DK.y.to;
    if (top0 - want < 140)
      want = top0 - 140;
    if (top0 + DK.focusH - want > SB_H - 60)
      want = top0 + DK.focusH - SB_H + 60;
    float end = DK.total - SB_H;
    want = want > end ? end : want;
    dk_scroll_to(want < 0 ? 0 : want, 0);
  }
  dk_bound();
  /* the head stays: Back over a band of the page's own colour once the page has moved under it */
  float hk = fminf(1, DK.y.v / 40);
  if (hk > 0 && PK <= 0.001f) {
    gfx_rect(0, 0, SB_W, 112, RGBA(18, 18, 20, (int)(255 * hk)));
    gfx_rrect_v(0, 112, SB_W, 32, 0, RGBA(18, 18, 20, (int)(255 * hk)), RGBA(18, 18, 20, 0));
  }
  if (PK <= 0.001f) {
    char lb[80] = "";
    int ep = 0;
    if (is_series() && DK.y.v > 400)
      snprintf(lb, sizeof lb, "%s", DC.sLbl[D.seasonIdx < D.nseasons ? D.seasonIdx : 0]), ep = 1;
    scrollbar_add(8, SB_H - 16, DK.total, SB_H, DK.y.to, dk_scroll_to, ep ? lb : NULL);
    if (DK.dd)
      dk_dropdown(ddX, ddY, ddW);
  }
  if (PK > 0.001f) {
    hit_trim(pageHits);
    gfx_offset_pop();
    gfx_opacity_pop();
    gfx_rect(0, 0, SB_W, SB_H, BLACK_A((int)(150 * PK)));
  }
  desk_back(dk_x(X0, desk_button_w("ph_back", T("Back"))), 36, NULL);
}
