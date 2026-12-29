/* The desktop style's controls: square, hairline-ruled, named in words. */
#ifndef SB_DESK_H
#define SB_DESK_H
#include <stdint.h>

#define DESK_PAPER RGB(0xee, 0xe6, 0xd8)
#define DESK_INK RGB(0x14, 0x12, 0x0e)
#define DESK_BTN_H 60.0f

/* the pointer is over that rectangle, as drawn now (the current offsets applied) */
int desk_over(float x, float y, float w, float h);
/* a button with an icon (NULL: none) and its words; primary: filled with the accent; focus: the keyboard's ring */
float desk_button_w(const char *icon, const char *label);
void desk_button(float x, float y, float w, const char *icon, const char *label, int primary, int focus);
/* a click on the drawn Back (the player and its own pointer handling ask) */
void desk_back_act(int a, int b);
/* "← Back" (or label) at x,y; a click goes back */
void desk_back(float x, float y, const char *label);
/* a small tracked capitals heading */
void desk_kicker(const char *s, float x, float y, uint32_t color);

#endif
