#include <string.h>
#include <stdlib.h>
#include "gfx.h"

static const u16 basePal[C_NUM] = {
	[C_BLACK]    = RGB15(0, 0, 0),
	[C_WHITE]    = RGB15(31, 31, 31),
	[C_ORANGE]   = RGB15(31, 14, 0),
	[C_RED]      = RGB15(31, 2, 2),
	[C_GREEN]    = RGB15(6, 31, 10),
	[C_PURPLE]   = RGB15(16, 7, 24),
	[C_LIME]     = RGB15(19, 31, 0),
	[C_DKRED]    = RGB15(9, 0, 0),
	[C_GRAY]     = RGB15(12, 12, 12),
	[C_DKGREEN]  = RGB15(1, 7, 2),
	[C_DKORANGE] = RGB15(10, 4, 0),
	[C_DKPURPLE] = RGB15(5, 1, 8),
	[C_DIMWHITE] = RGB15(22, 22, 22),
};

void gfxSetPalette(u16 *pal, bool invert, bool redAlert) {
	for (int i = 0; i < C_NUM; i++) pal[i] = basePal[i];
	if (invert) {
		pal[C_BLACK] = basePal[C_WHITE];
		pal[C_WHITE] = basePal[C_BLACK];
	}
	if (redAlert) pal[C_BLACK] = RGB15(14, 0, 0);
}

void gfxClear(u8 *fb, u8 c) {
	memset(fb, c, SCR_W * SCR_H);
}

void gfxRect(u8 *fb, int x, int y, int w, int h, u8 c) {
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > SCR_W) w = SCR_W - x;
	if (y + h > SCR_H) h = SCR_H - y;
	if (w <= 0 || h <= 0) return;
	for (int j = 0; j < h; j++) memset(fb + (y + j) * SCR_W + x, c, w);
}

void gfxHLine(u8 *fb, int x, int y, int w, u8 c) { gfxRect(fb, x, y, w, 1, c); }
void gfxVLine(u8 *fb, int x, int y, int h, u8 c) { gfxRect(fb, x, y, 1, h, c); }

void gfxFrame(u8 *fb, int x, int y, int w, int h, u8 c) {
	gfxHLine(fb, x, y, w, c);
	gfxHLine(fb, x, y + h - 1, w, c);
	gfxVLine(fb, x, y, h, c);
	gfxVLine(fb, x + w - 1, y, h, c);
}

static inline void plot(u8 *fb, int x, int y, u8 c) {
	if ((unsigned)x < SCR_W && (unsigned)y < SCR_H) fb[y * SCR_W + x] = c;
}

void gfxLine(u8 *fb, int x0, int y0, int x1, int y1, u8 c) {
	int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
	int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
	int err = dx + dy;
	for (;;) {
		plot(fb, x0, y0, c);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
}

void gfxCircle(u8 *fb, int cx, int cy, int r, u8 c) {
	int x = r, y = 0, err = 1 - r;
	while (x >= y) {
		plot(fb, cx + x, cy + y, c); plot(fb, cx - x, cy + y, c);
		plot(fb, cx + x, cy - y, c); plot(fb, cx - x, cy - y, c);
		plot(fb, cx + y, cy + x, c); plot(fb, cx - y, cy + x, c);
		plot(fb, cx + y, cy - x, c); plot(fb, cx - y, cy - x, c);
		y++;
		if (err < 0) err += 2 * y + 1;
		else { x--; err += 2 * (y - x) + 1; }
	}
}

void gfxBlit(u8 *fb, int x, int y, int w, int h, const u8 *src) {
	for (int j = 0; j < h; j++) {
		int py = y + j;
		if ((unsigned)py >= SCR_H) continue;
		int sx = 0, dx = x, n = w;
		if (dx < 0) { sx = -dx; n += dx; dx = 0; }
		if (dx + n > SCR_W) n = SCR_W - dx;
		if (n > 0) memcpy(fb + py * SCR_W + dx, src + j * w + sx, n);
	}
}

int gfxStampW(int id) { return stamps[id].w; }
int gfxStampH(int id) { return stamps[id].h; }

void gfxStamp(u8 *fb, int id, int x, int y, u8 c) {
	const Stamp *s = &stamps[id];
	int stride = (s->w + 7) >> 3;
	for (int j = 0; j < s->h; j++) {
		int py = y + j;
		if ((unsigned)py >= SCR_H) continue;
		const u8 *row = s->bits + j * stride;
		u8 *dst = fb + py * SCR_W;
		for (int i = 0; i < s->w; i++) {
			if (row[i >> 3] & (0x80 >> (i & 7))) {
				int px = x + i;
				if ((unsigned)px < SCR_W) dst[px] = c;
			}
		}
	}
}

void gfxText(u8 *fb, int x, int y, const char *s, u8 c, int scale) {
	for (; *s; s++, x += 6 * scale) {
		int ch = (u8)*s;
		if (ch < 32 || ch > 127) ch = '?';
		const u8 *g = hud_font + (ch - 32) * 10;
		for (int j = 0; j < 10; j++)
			for (int i = 0; i < 6; i++)
				if (g[j] & (0x80 >> i)) {
					if (scale == 1) plot(fb, x + i, y + j, c);
					else gfxRect(fb, x + i * scale, y + j * scale, scale, scale, c);
				}
	}
}

//    -a-
//   f   b
//    -g-
//   e   c
//    -d-
static const u8 segMask[10] = {
	0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

void gfxSeg7(u8 *fb, int x, int y, int w, int h, int t, int digit, u8 on, u8 off) {
	u8 m = (digit >= 0 && digit <= 9) ? segMask[digit] : 0;
	int hh = h / 2;
	#define SEG(bit, sx, sy, sw, sh) gfxRect(fb, sx, sy, sw, sh, (m & (bit)) ? on : off)
	SEG(0x01, x + t, y, w - 2 * t, t);                    // a
	SEG(0x02, x + w - t, y + t, t, hh - t - 1);            // b
	SEG(0x04, x + w - t, y + hh + 1, t, hh - t - 1);       // c
	SEG(0x08, x + t, y + h - t, w - 2 * t, t);            // d
	SEG(0x10, x, y + hh + 1, t, hh - t - 1);               // e
	SEG(0x20, x, y + t, t, hh - t - 1);                    // f
	SEG(0x40, x + t, y + hh - t / 2, w - 2 * t, t);       // g
	#undef SEG
}

void gfxHazard(u8 *fb, int y, int h, int scroll) {
	for (int j = 0; j < h; j++) {
		u8 *row = fb + (y + j) * SCR_W;
		for (int i = 0; i < SCR_W; i++)
			row[i] = (((i + j + scroll) >> 3) & 1) ? C_ORANGE : C_BLACK;
	}
}

// flat-topped hexagon, filled
void gfxHex(u8 *fb, int cx, int cy, int r, u8 c) {
	int hh = (r * 222) >> 8;   // r*sqrt(3)/2
	for (int dy = -hh; dy <= hh; dy++) {
		int half = r - ((abs(dy) * 148) >> 8);   // r - |dy|/sqrt(3)
		gfxHLine(fb, cx - half, cy + dy, half * 2 + 1, c);
	}
}
