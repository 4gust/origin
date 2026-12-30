/* iOS: the app's chrome in UIKit (native_ui.m): the tab bar, Settings as grouped tables, the search field, dialogs and
   action sheets, SF Pro and SF Symbols. The pages stay the app's own.

   Declared as it is drawn: between ios_ui_frame_begin and ios_ui_frame_end a screen says what of these is up this frame,
   and what nobody declared goes. A tap on any of them is queued and handed over at the next frame begin (the app's
   thread), so nothing changes under a frame being drawn. Positions are layout units. */
#ifndef SB_NATIVE_UI_H
#define SB_NATIVE_UI_H
#include <stddef.h>

typedef void (*IosAct)(int id, const char *text);

void ios_ui_frame_begin(float layoutW, float layoutH);
void ios_ui_frame_end(void);

/* the icon drawn as an SF Symbol into a px x px alpha picture; 0: it has none */
const char *ios_symbol_name(const char *icon); /* the SF Symbol's name; NULL: none */
int ios_symbol(const char *icon, int px, unsigned char *out);
int ios_system_font(char *path, size_t cap); /* SF Pro's file */

typedef struct {
  int id;
  const char *title, *symbol;
} IosTab;
void ios_tabs(const IosTab *t, int n, int selected, IosAct act);
float ios_tabs_height(void); /* what the bar takes at the bottom, the home indicator's room included */

enum { IOS_ROW_NAV, IOS_ROW_SWITCH, IOS_ROW_VALUE, IOS_ROW_ACTION, IOS_ROW_DESTRUCTIVE, IOS_ROW_CHECK, IOS_ROW_INFO };
typedef struct {
  int kind, id, section, on, off; /* off: greyed */
  const char *title, *detail, *value, *symbol;
} IosRow;
/* level 0 is the root (a large title); a higher one is pushed, a lower one popped back to. back: the native Back or a
   swipe from the edge took a level away */
void ios_list(int level, const char *title, const char *header, const IosRow *rows, int n, IosAct tap, IosAct back);

void ios_search(float x, float y, float w, float h, const char *placeholder, const char *text, IosAct change,
                IosAct done, IosAct cancel);
void ios_search_blur(void); /* the keyboard put away */

typedef struct {
  const char *title, *symbol;
  int id, destructive;
} IosChoice;
/* a sheet (sheet 1; on a tablet by the rectangle) or an alert. cancel: its label, id -1. Gone once answered, until
   nothing declares it for a frame */
void ios_dialog(int sheet, const char *title, const char *message, const IosChoice *c, int n, const char *cancel,
                float x, float y, float w, float h, IosAct act);

void ios_edge_back(IosAct back); /* a swipe in from the screen's edge */
#endif
