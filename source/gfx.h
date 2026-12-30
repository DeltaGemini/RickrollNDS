#pragma once
#include <nds.h>
#include "assets_gen.h"

#define SCR_W 256
#define SCR_H 192

// palette indices
enum {
	C_BLACK, C_WHITE, C_ORANGE, C_RED, C_GREEN, C_PURPLE, C_LIME, C_DKRED,
	C_GRAY, C_DKGREEN, C_DKORANGE, C_DKPURPLE, C_DIMWHITE,
	C_NUM
};

void gfxSetPalette(u16 *pal, bool invert, bool redAlert);

void gfxClear(u8 *fb, u8 c);
void gfxRect(u8 *fb, int x, int y, int w, int h, u8 c);
void gfxFrame(u8 *fb, int x, int y, int w, int h, u8 c);
void gfxHLine(u8 *fb, int x, int y, int w, u8 c);
void gfxVLine(u8 *fb, int x, int y, int h, u8 c);
void gfxLine(u8 *fb, int x0, int y0, int x1, int y1, u8 c);
void gfxCircle(u8 *fb, int cx, int cy, int r, u8 c);

// copy a w*h 8bpp image
void gfxBlit(u8 *fb, int x, int y, int w, int h, const u8 *src);

// 1bpp pre-rendered text
void gfxStamp(u8 *fb, int id, int x, int y, u8 c);
int  gfxStampW(int id);
int  gfxStampH(int id);

// 6x10 HUD font
void gfxText(u8 *fb, int x, int y, const char *s, u8 c, int scale);

// widgets
void gfxSeg7(u8 *fb, int x, int y, int w, int h, int t, int digit, u8 on, u8 off);
void gfxHazard(u8 *fb, int y, int h, int scroll);
void gfxHex(u8 *fb, int cx, int cy, int r, u8 c);
