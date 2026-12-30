/* iOS: the app's chrome in UIKit, see native_ui.h. Everything here runs on the main thread, which is the app's own. */
#import <UIKit/UIKit.h>
#import <CoreText/CoreText.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <stdio.h>
#include <string.h>
#include "platform/ios/native_ui.h"

static float layW = 1, layH = 1;
static unsigned frameNo;

/* ---- what was tapped, for the next frame ---- */
static struct {
  IosAct act;
  int id;
  char text[256];
} queue[16];
static int nqueue;
static void post(IosAct act, int which, const char *text) {
  if (!act || nqueue >= 16)
    return;
  queue[nqueue].act = act;
  queue[nqueue].id = which;
  snprintf(queue[nqueue].text, sizeof queue[0].text, "%s", text ? text : "");
  nqueue++;
  static Uint32 wake; /* (a resting screen draws again, and the frame takes the tap) */
  if (!wake)
    wake = SDL_RegisterEvents(1);
  if (wake == (Uint32)-1)
    return;
  SDL_Event e;
  SDL_zero(e);
  e.type = wake;
  SDL_PushEvent(&e);
}

static UIWindow *window(void) { /* SDL's (the keyboard's windows have controllers too) */
  Class sdl = NSClassFromString(@"SDL_uikitviewcontroller");
  UIWindow *any = nil;
  for (UIScene *s in UIApplication.sharedApplication.connectedScenes)
    if ([s isKindOfClass:UIWindowScene.class])
      for (UIWindow *w in ((UIWindowScene *)s).windows) {
        if (sdl && [w.rootViewController isKindOfClass:sdl])
          return w;
        if (!any && w.rootViewController && w.isKeyWindow)
          any = w;
      }
  return any;
}
static UIViewController *root(void) {
  return window().rootViewController;
}
static CGFloat unit(void) { /* points per layout unit */
  CGFloat w = root().view.bounds.size.width;
  return w > 0 && layW > 0 ? w / layW : 1;
}
static NSString *str(const char *s) {
  NSString *n = s ? [NSString stringWithUTF8String:s] : nil;
  return n ? n : @"";
}
static UIImage *symbol(const char *name) {
  return name && *name ? [UIImage systemImageNamed:str(name)] : nil;
}

/* ---- SF Symbols and SF Pro ---- */
static const struct {
  const char *icon, *symbol;
} SYMBOLS[] = {
  { "ph_home", "house.fill" },           { "ph_search", "magnifyingglass" },
  { "ph_lib", "bookmark" },              { "ph_back", "chevron.backward" },
  { "ph_close", "xmark" },               { "ph_more", "ellipsis" },
  { "ph_info", "info.circle" },          { "ph_down", "chevron.down" },
  { "ph_download", "arrow.down.circle" }, { "ph_videos", "play.rectangle" },
  { "ph_live", "tv" },                   { "ph_guide", "list.bullet.rectangle" },
  { "ph_list", "list.bullet" },          { "ph_disc", "safari" },
  { "ph_pip", "pip.enter" },             { "ph_pipback", "pip.exit" },
  { "play", "play.fill" },               { "restart", "arrow.counterclockwise" },
  { "info", "info.circle" },             { "similar", "square.stack" },
  { "trailer", "film" },                 { "check", "checkmark" },
  { "plus", "plus" },                    { "minus", "minus" },
  { "eyeOff", "eye.slash" },             { "eye", "eye" },
  { "set_logs", "doc.text" },            { "set_look", "paintpalette" },
  { "set_lang", "globe" },               { "set_subs", "captions.bubble" },
  { "set_aud", "speaker.wave.2" },       { "set_play", "play.circle" },
  { "set_net", "network" },              { "set_addon", "puzzlepiece.extension" },
  { "set_acct", "person.crop.circle" },  { "set_keys", "key" },
  { "set_out", "rectangle.portrait.and.arrow.right" },
  { "set_tabs", "rectangle.split.3x1" }, { "chip_search", "magnifyingglass" },
  { "chip_set", "gearshape" },           { "search_box", "magnifyingglass" },
  { "backspace", "delete.left" },        { "p_play", "play.fill" },
  { "p_pause", "pause.fill" },           { "p_rw", "backward.fill" },
  { "p_ff", "forward.fill" },            { "p_eps", "rectangle.stack" },
  { "p_src", "square.stack.3d.up" },     { "p_asp", "aspectratio" },
  { "p_next", "forward.end.fill" },      { "p_prev", "backward.end.fill" },
  { "p_skip", "forward.end" },           { "p_spk", "speaker.wave.2.fill" },
  { "p_subs", "captions.bubble" },       { "p_aud", "speaker.wave.2" },
  { "p_lock", "lock.fill" },             { "p_speed", "speedometer" },
  { "p_bright", "sun.max.fill" },        { "p_ffx", "forward.fill" },
  { "p_rwx", "backward.fill" },          { "p_nsrc", "arrow.triangle.2.circlepath" },
  { "p_sleep", "moon.zzz" },             { "refresh", "arrow.clockwise" },
  { "shuffle", "shuffle" },              { "reviews", "star.bubble" },
  { "saved", "bookmark.fill" },          { "lib_all", "square.grid.2x2" },
  { "lib_movie", "film" },               { "lib_series", "tv" },
  { "lib_prog", "clock" },               { "lib_seen", "eye" },
  { "lib_new", "sparkles" },             { "lib_sort", "arrow.up.arrow.down" },
  { "d_award", "rosette" },              { "trend", "chart.line.uptrend.xyaxis" },
  { "lt_star", "star" },                 { "g_star", "star.fill" },
  { "g_heart", "heart" },                { "g_bolt", "bolt" },
  { "g_spark", "sparkles" },             { "g_stack", "square.stack.3d.up" },
  { "g_usb", "externaldrive" },          { "g_phone", "iphone" },
  { "g_wifi", "wifi" },                  { "g_dpad", "dpad" },
  { "g_back", "arrow.uturn.backward" },  { "g_speed", "speedometer" },
  { "g_chip", "cpu" },                   { "g_sync", "arrow.triangle.2.circlepath" },
  { "g_type", "textformat" },            { "g_bug", "ant" },
  { "nav_set", "gearshape" },            { "nav_search", "magnifyingglass" },
  { "d_country", "globe" },
};
static const char *symbol_of(const char *icon) {
  for (size_t i = 0; i < sizeof SYMBOLS / sizeof *SYMBOLS; i++)
    if (!strcmp(SYMBOLS[i].icon, icon))
      return SYMBOLS[i].symbol;
  return NULL;
}
const char *ios_symbol_name(const char *icon) {
  return icon ? symbol_of(icon) : NULL;
}
int ios_symbol(const char *icon, int px, unsigned char *out) {
  const char *name = symbol_of(icon);
  if (!name || px <= 0)
    return 0;
  UIImageSymbolConfiguration *conf =
      [UIImageSymbolConfiguration configurationWithPointSize:px * 0.8 weight:UIImageSymbolWeightMedium];
  UIImage *img = [UIImage systemImageNamed:str(name) withConfiguration:conf];
  if (!img || img.size.width <= 0 || img.size.height <= 0)
    return 0;
  CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
  CGContextRef c = CGBitmapContextCreate(NULL, px, px, 8, (size_t)px * 4, rgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
  CGColorSpaceRelease(rgb);
  if (!c)
    return 0;
  CGFloat fit = MIN((px * 0.96) / img.size.width, (px * 0.96) / img.size.height), k = MIN(fit, 1.0);
  CGSize s = CGSizeMake(img.size.width * k, img.size.height * k);
  CGContextTranslateCTM(c, 0, px);
  CGContextScaleCTM(c, 1, -1);
  UIGraphicsPushContext(c);
  [[img imageWithTintColor:UIColor.whiteColor renderingMode:UIImageRenderingModeAlwaysOriginal]
      drawInRect:CGRectMake((px - s.width) / 2, (px - s.height) / 2, s.width, s.height)];
  UIGraphicsPopContext();
  const unsigned char *d = CGBitmapContextGetData(c);
  size_t row = CGBitmapContextGetBytesPerRow(c);
  for (int y = 0; y < px; y++)
    for (int x = 0; x < px; x++)
      out[(size_t)y * px + x] = d[(size_t)y * row + (size_t)x * 4 + 3]; /* the symbol's own coverage */
  CGContextRelease(c);
  return 1;
}
int ios_system_font(char *path, size_t cap) {
  CTFontRef f = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, 17, NULL);
  CFURLRef u = f ? CTFontCopyAttribute(f, kCTFontURLAttribute) : NULL;
  int ok = u && CFURLGetFileSystemRepresentation(u, true, (UInt8 *)path, (CFIndex)cap);
  if (u)
    CFRelease(u);
  if (f)
    CFRelease(f);
  return ok;
}

/* ---- the tab bar ---- */
@interface OriginChrome : NSObject <UITabBarDelegate, UISearchBarDelegate, UIGestureRecognizerDelegate>
@end
static OriginChrome *chrome(void) {
  static OriginChrome *c;
  if (!c)
    c = [OriginChrome new];
  return c;
}
static UITabBar *tabs;
static IosAct tabsAct, searchChange, searchDone, searchCancel, edgeAct;
static unsigned tabsSeen, searchSeen, listSeen, dialogSeen, edgeSeen;
static NSString *tabsSig;
void ios_tabs(const IosTab *t, int n, int selected, IosAct act) {
  UIView *v = root().view;
  if (!v)
    return;
  tabsSeen = frameNo;
  tabsAct = act;
  if (!tabs) {
    tabs = [[UITabBar alloc] initWithFrame:CGRectZero];
    tabs.delegate = chrome();
    tabs.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
  }
  NSMutableString *sig = [NSMutableString string];
  for (int i = 0; i < n; i++)
    [sig appendFormat:@"%d:%s;", t[i].id, t[i].title];
  if (![sig isEqualToString:tabsSig]) {
    tabsSig = sig;
    NSMutableArray *items = [NSMutableArray array];
    for (int i = 0; i < n; i++)
      [items addObject:[[UITabBarItem alloc] initWithTitle:str(t[i].title) image:symbol(t[i].symbol) tag:t[i].id]];
    [tabs setItems:items animated:NO];
  }
  for (UITabBarItem *it in tabs.items)
    if (it.tag == selected && tabs.selectedItem != it)
      tabs.selectedItem = it;
  if (selected < 0 && tabs.selectedItem)
    tabs.selectedItem = nil;
  if (tabs.superview != v)
    [v addSubview:tabs];
  CGFloat h = [tabs sizeThatFits:v.bounds.size].height; /* (the home indicator's room may be in it already) */
  if (h < 49 + v.safeAreaInsets.bottom)
    h = 49 + v.safeAreaInsets.bottom;
  CGRect f = CGRectMake(0, v.bounds.size.height - h, v.bounds.size.width, h);
  if (!CGRectEqualToRect(tabs.frame, f))
    tabs.frame = f;
  tabs.hidden = NO;
}
float ios_tabs_height(void) {
  UIView *v = root().view;
  CGFloat h = tabs && !tabs.hidden && tabs.frame.size.height > 0 ? tabs.frame.size.height
                                                                  : 49 + (v ? v.safeAreaInsets.bottom : 0);
  return (float)(h / unit());
}

/* ---- Settings: grouped tables in a navigation controller ---- */
@interface OriginRow : NSObject
@property(nonatomic) int kind, rowId, section, on, off;
@property(nonatomic, copy) NSString *title, *detail, *value, *symbolName;
@end
@implementation OriginRow
@end

@interface OriginList : UITableViewController
@property(nonatomic, strong) NSArray<NSArray<OriginRow *> *> *sections;
@property(nonatomic, copy) NSString *header, *signature;
@property(nonatomic) IosAct tap;
@end
@implementation OriginList
- (NSInteger)numberOfSectionsInTableView:(UITableView *)t {
  return self.sections.count;
}
- (NSInteger)tableView:(UITableView *)t numberOfRowsInSection:(NSInteger)s {
  return self.sections[s].count;
}
- (NSString *)tableView:(UITableView *)t titleForHeaderInSection:(NSInteger)s {
  return s == 0 && self.header.length ? self.header : nil;
}
- (UITableViewCell *)tableView:(UITableView *)t cellForRowAtIndexPath:(NSIndexPath *)p {
  OriginRow *r = self.sections[p.section][p.row];
  UITableViewCell *c = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:nil];
  UIListContentConfiguration *u = r.detail.length || r.kind == IOS_ROW_INFO ? UIListContentConfiguration.subtitleCellConfiguration
                                                                          : UIListContentConfiguration.valueCellConfiguration;
  u.text = r.title;
  u.secondaryText = r.detail.length ? r.detail : (r.kind == IOS_ROW_VALUE || r.kind == IOS_ROW_INFO ? r.value : nil);
  u.secondaryTextProperties.color = UIColor.secondaryLabelColor;
  if (r.detail.length && r.value.length && r.kind == IOS_ROW_VALUE)
    u.secondaryText = [NSString stringWithFormat:@"%@\n%@", r.value, r.detail];
  if (r.symbolName.length)
    u.image = [UIImage systemImageNamed:r.symbolName];
  if (r.kind == IOS_ROW_ACTION)
    u.textProperties.color = self.view.tintColor;
  if (r.kind == IOS_ROW_DESTRUCTIVE) {
    u.textProperties.color = UIColor.systemRedColor;
    u.imageProperties.tintColor = UIColor.systemRedColor;
  }
  c.contentConfiguration = u;
  c.accessoryType = UITableViewCellAccessoryNone;
  if (r.kind == IOS_ROW_NAV || r.kind == IOS_ROW_VALUE)
    c.accessoryType = UITableViewCellAccessoryDisclosureIndicator;
  if (r.kind == IOS_ROW_CHECK && r.on)
    c.accessoryType = UITableViewCellAccessoryCheckmark;
  if (r.kind == IOS_ROW_SWITCH) {
    UISwitch *sw = [UISwitch new];
    sw.on = r.on != 0;
    sw.enabled = !r.off;
    sw.tag = r.rowId;
    [sw addTarget:self action:@selector(flip:) forControlEvents:UIControlEventValueChanged];
    c.accessoryView = sw;
    c.selectionStyle = UITableViewCellSelectionStyleNone;
  }
  if (r.kind == IOS_ROW_INFO)
    c.selectionStyle = UITableViewCellSelectionStyleNone;
  c.userInteractionEnabled = !r.off;
  c.contentView.alpha = r.off ? 0.4 : 1;
  return c;
}
- (void)flip:(UISwitch *)sw {
  post(self.tap, (int)sw.tag, NULL);
}
- (void)tableView:(UITableView *)t didSelectRowAtIndexPath:(NSIndexPath *)p {
  [t deselectRowAtIndexPath:p animated:YES];
  OriginRow *r = self.sections[p.section][p.row];
  if (r.kind != IOS_ROW_SWITCH && r.kind != IOS_ROW_INFO)
    post(self.tap, r.rowId, NULL);
}
@end

@interface OriginNav : UINavigationController <UINavigationControllerDelegate>
@property(nonatomic) NSUInteger declared;
@property(nonatomic) IosAct back;
@end
@implementation OriginNav
- (void)navigationController:(UINavigationController *)n didShowViewController:(UIViewController *)v animated:(BOOL)a {
  NSUInteger shown = self.viewControllers.count;
  if (shown && shown < self.declared) {
    for (NSUInteger i = shown; i < self.declared; i++)
      post(self.back, 0, NULL);
    self.declared = shown;
  }
}
@end
static OriginNav *nav;

void ios_list(int level, const char *title, const char *header, const IosRow *rows, int n, IosAct tap, IosAct back) {
  UIViewController *rc = root();
  UIView *v = rc.view;
  if (!v)
    return;
  listSeen = frameNo;
  if (!nav) {
    nav = [OriginNav new];
    nav.delegate = nav;
    nav.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    nav.navigationBar.prefersLargeTitles = YES;
    [rc addChildViewController:nav];
    [v addSubview:nav.view];
    [nav didMoveToParentViewController:rc];
  }
  nav.back = back;
  NSUInteger want = (NSUInteger)level + 1;
  BOOL animate = nav.viewControllers.count > 0 && !nav.view.hidden;
  if (nav.viewControllers.count > want) {
    nav.declared = want;
    [nav setViewControllers:[nav.viewControllers subarrayWithRange:NSMakeRange(0, want)] animated:animate];
  }
  while (nav.viewControllers.count < want) {
    OriginList *l = [[OriginList alloc] initWithStyle:UITableViewStyleInsetGrouped];
    l.navigationItem.largeTitleDisplayMode = nav.viewControllers.count ? UINavigationItemLargeTitleDisplayModeNever
                                                                        : UINavigationItemLargeTitleDisplayModeAlways;
    nav.declared = nav.viewControllers.count + 1;
    [nav pushViewController:l animated:animate];
  }
  nav.declared = want;
  OriginList *l = (OriginList *)nav.viewControllers[want - 1];
  if (![l isKindOfClass:OriginList.class])
    return;
  l.tap = tap;
  NSString *t = str(title);
  if (![l.title isEqualToString:t])
    l.title = t;
  NSMutableString *sig = [NSMutableString stringWithFormat:@"%s|", header ? header : ""];
  for (int i = 0; i < n; i++)
    [sig appendFormat:@"%d,%d,%d,%d,%d,%s,%s,%s;", rows[i].kind, rows[i].id, rows[i].section, rows[i].on, rows[i].off,
                      rows[i].title ? rows[i].title : "", rows[i].detail ? rows[i].detail : "",
                      rows[i].value ? rows[i].value : ""];
  if (![sig isEqualToString:l.signature]) {
    l.signature = sig;
    NSMutableArray *sections = [NSMutableArray array];
    NSMutableArray *cur = nil;
    int section = -1;
    for (int i = 0; i < n; i++) {
      if (!cur || rows[i].section != section) {
        section = rows[i].section;
        cur = [NSMutableArray array];
        [sections addObject:cur];
      }
      OriginRow *r = [OriginRow new];
      r.kind = rows[i].kind;
      r.rowId = rows[i].id;
      r.on = rows[i].on;
      r.off = rows[i].off;
      r.title = str(rows[i].title);
      r.detail = str(rows[i].detail);
      r.value = str(rows[i].value);
      r.symbolName = str(rows[i].symbol);
      [cur addObject:r];
    }
    l.sections = sections;
    l.header = str(header);
    [l.tableView reloadData];
  }
  CGRect f = v.bounds;
  if (tabs && !tabs.hidden)
    f.size.height -= tabs.frame.size.height;
  if (!CGRectEqualToRect(nav.view.frame, f))
    nav.view.frame = f;
  nav.view.hidden = NO;
  if (tabs && tabs.superview == v)
    [v bringSubviewToFront:tabs];
}

/* ---- the search field ---- */
static UISearchBar *search;
void ios_search(float x, float y, float w, float h, const char *placeholder, const char *text, IosAct change,
                IosAct done, IosAct cancel) {
  UIView *v = root().view;
  if (!v)
    return;
  BOOL fresh = !search || search.hidden;
  searchSeen = frameNo;
  searchChange = change;
  searchDone = done;
  searchCancel = cancel;
  if (!search) {
    search = [[UISearchBar alloc] initWithFrame:CGRectZero];
    search.delegate = chrome();
    search.searchBarStyle = UISearchBarStyleMinimal;
    search.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    search.autocorrectionType = UITextAutocorrectionTypeNo;
    search.returnKeyType = UIReturnKeySearch;
  }
  if (search.superview != v)
    [v addSubview:search];
  NSString *p = str(placeholder), *s = str(text);
  if (![search.placeholder isEqualToString:p])
    search.placeholder = p;
  if (![search.text isEqualToString:s])
    search.text = s;
  CGFloat k = unit();
  CGRect f = CGRectMake(x * k, y * k, w * k, h * k);
  if (!CGRectEqualToRect(search.frame, f))
    search.frame = f;
  search.hidden = NO;
  if (fresh && !s.length)
    [search becomeFirstResponder];
}
void ios_search_blur(void) {
  if (search.isFirstResponder)
    [search resignFirstResponder];
}

/* ---- dialogs and action sheets ---- */
static UIAlertController *dialog;
static NSString *dialogSig, *answeredSig;
static void dialog_close(void) {
  if (!dialog)
    return;
  UIAlertController *d = dialog;
  dialog = nil;
  dialogSig = nil;
  [d dismissViewControllerAnimated:YES completion:nil];
}
void ios_dialog(int sheet, const char *title, const char *message, const IosChoice *c, int n, const char *cancel,
                float x, float y, float w, float h, IosAct act) {
  dialogSeen = frameNo;
  NSMutableString *sig = [NSMutableString stringWithFormat:@"%d|%s|%s|", sheet, title ? title : "", message ? message : ""];
  for (int i = 0; i < n; i++)
    [sig appendFormat:@"%s,%d;", c[i].title, c[i].id];
  if ([sig isEqualToString:answeredSig] || (dialog && [sig isEqualToString:dialogSig]))
    return;
  if (dialog) {
    dialog_close();
    return; /* (the next frame presents the new one) */
  }
  UIViewController *top = root();
  if (top.presentedViewController)
    return;
  UIAlertController *d = [UIAlertController alertControllerWithTitle:title && *title ? str(title) : nil
                                                             message:message && *message ? str(message) : nil
                                                      preferredStyle:sheet ? UIAlertControllerStyleActionSheet
                                                                           : UIAlertControllerStyleAlert];
  d.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
  void (^answer)(int) = ^(int choice) {
    answeredSig = sig;
    dialog = nil;
    dialogSig = nil;
    post(act, choice, NULL);
  };
  for (int i = 0; i < n; i++) {
    int choice = c[i].id;
    UIAlertAction *a = [UIAlertAction actionWithTitle:str(c[i].title)
                                                style:c[i].destructive ? UIAlertActionStyleDestructive
                                                                       : UIAlertActionStyleDefault
                                              handler:^(UIAlertAction *x1) {
                                                answer(choice);
                                              }];
    UIImage *img = symbol(c[i].symbol);
    if (img && sheet)
      [a setValue:img forKey:@"image"];
    [d addAction:a];
  }
  if (cancel && *cancel)
    [d addAction:[UIAlertAction actionWithTitle:str(cancel)
                                          style:UIAlertActionStyleCancel
                                        handler:^(UIAlertAction *x1) {
                                          answer(-1);
                                        }]];
  if (sheet && UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad) { /* (a phone's comes up from
                                                                                             the bottom) */    CGFloat k = unit();
    CGRect r = CGRectMake(x * k, y * k, w * k, h * k);
    if (r.size.width <= 0 || r.size.height <= 0)
      r = CGRectMake(top.view.bounds.size.width / 2, top.view.bounds.size.height / 2, 1, 1);
    d.popoverPresentationController.sourceView = top.view;
    d.popoverPresentationController.sourceRect = r;
    d.popoverPresentationController.permittedArrowDirections = UIPopoverArrowDirectionAny;
  }
  dialog = d;
  dialogSig = sig;
  [top presentViewController:d animated:YES completion:nil];
}

/* ---- the swipe back ---- */
static UIScreenEdgePanGestureRecognizer *edge;
void ios_edge_back(IosAct back) {
  UIView *v = root().view;
  if (!v)
    return;
  edgeSeen = frameNo;
  edgeAct = back;
  if (!edge) {
    edge = [[UIScreenEdgePanGestureRecognizer alloc] initWithTarget:chrome() action:@selector(edge:)];
    edge.edges = UIApplication.sharedApplication.userInterfaceLayoutDirection == UIUserInterfaceLayoutDirectionRightToLeft
                     ? UIRectEdgeRight
                     : UIRectEdgeLeft;
    edge.delegate = chrome();
    [v addGestureRecognizer:edge];
  }
  edge.enabled = YES;
}

@implementation OriginChrome
- (void)tabBar:(UITabBar *)t didSelectItem:(UITabBarItem *)item {
  post(tabsAct, (int)item.tag, NULL);
}
- (void)searchBar:(UISearchBar *)s textDidChange:(NSString *)text {
  post(searchChange, 0, text.UTF8String);
}
- (void)searchBarSearchButtonClicked:(UISearchBar *)s {
  [s resignFirstResponder];
  post(searchDone, 0, s.text.UTF8String);
}
- (void)searchBarTextDidBeginEditing:(UISearchBar *)s {
  [s setShowsCancelButton:YES animated:YES];
}
- (void)searchBarTextDidEndEditing:(UISearchBar *)s {
  [s setShowsCancelButton:NO animated:YES];
}
- (void)searchBarCancelButtonClicked:(UISearchBar *)s {
  s.text = @"";
  [s resignFirstResponder];
  post(searchCancel, 0, NULL);
}
- (void)edge:(UIScreenEdgePanGestureRecognizer *)g {
  if (g.state == UIGestureRecognizerStateEnded) {
    CGPoint t = [g translationInView:g.view];
    if (fabs(t.x) > 50)
      post(edgeAct, 0, NULL);
  }
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)g {
  return !nav || nav.view.hidden || nav.viewControllers.count <= 1; /* (the tables swipe back themselves) */
}
@end

void ios_ui_frame_begin(float layoutW, float layoutH) {
  layW = layoutW;
  layH = layoutH;
  frameNo++;
  int n = nqueue;
  nqueue = 0;
  for (int i = 0; i < n; i++) {
    IosAct act = queue[i].act;
    int which = queue[i].id;
    char text[256];
    memcpy(text, queue[i].text, sizeof text);
    act(which, text);
  }
}
void ios_ui_frame_end(void) {
  if (tabs && tabsSeen != frameNo)
    tabs.hidden = YES;
  if (search && searchSeen != frameNo && !search.hidden) {
    [search resignFirstResponder];
    search.hidden = YES;
  }
  if (nav && listSeen != frameNo && !nav.view.hidden) {
    nav.view.hidden = YES;
    nav.declared = 1;
    if (nav.viewControllers.count > 1)
      [nav popToRootViewControllerAnimated:NO];
  }
  if (dialogSeen != frameNo) {
    dialog_close();
    answeredSig = nil;
  }
  if (edge && edgeSeen != frameNo)
    edge.enabled = NO;
}
