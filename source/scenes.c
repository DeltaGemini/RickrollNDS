#include <stdio.h>
#include <string.h>
#include "scenes.h"

// "Never Gonna Give You Up" runs at roughly 113 BPM
#define BEAT_MS 531
#define BOOT_MS 3200
#define TITLE_MS 6400
#define SEG_MS (BEAT_MS * 8)
#define OUTRO_MS 7000

enum { SC_BOOT, SC_TITLE, SC_WORDS, SC_WARNING, SC_EPISODE, SC_WORDS2, SC_TARGET, SC_CONGRATS, SC_ERROR };

static int sceneAt(const SceneIn *in, u32 *local, int *index) {
	u32 t = in->t;
	*index = 0;
	if (!in->audioOk) { *local = t; return SC_ERROR; }
	if (t < BOOT_MS) { *local = t; return SC_BOOT; }
	if (t < BOOT_MS + TITLE_MS) { *local = t - BOOT_MS; return SC_TITLE; }
	if (in->len > 40000 && t + OUTRO_MS > in->len) { *local = t - (in->len - OUTRO_MS); return SC_CONGRATS; }
	u32 u = t - BOOT_MS - TITLE_MS;
	u32 seg = u / SEG_MS;
	*local = u % SEG_MS;
	*index = seg / 5;
	static const int cycle[5] = { SC_WORDS, SC_WARNING, SC_EPISODE, SC_WORDS2, SC_TARGET };
	return cycle[seg % 5];
}

static void stampCentered(u8 *fb, int id, int cy, u8 c) {
	gfxStamp(fb, id, (SCR_W - gfxStampW(id)) / 2, cy - gfxStampH(id) / 2, c);
}

// Left-aligned stack of lines, vertically centred, in the style of a TV title card
static void titleCard(u8 *fb, const int *ids, int n, u8 c) {
	int h = 0;
	for (int i = 0; i < n; i++) h += gfxStampH(ids[i]) + (i ? (i == 1 ? 10 : 6) : 0);
	int y = (SCR_H - h) / 2;
	for (int i = 0; i < n; i++) {
		if (i) y += i == 1 ? 10 : 6;
		gfxStamp(fb, ids[i], 16, y, c);
		y += gfxStampH(ids[i]);
	}
}

static void sceneBoot(u8 *fb, const SceneIn *in, u32 t) {
	gfxClear(fb, C_BLACK);
	char src[48];
	snprintf(src, sizeof src, "LOADING %.30s", in->src);
	const char *lines[] = {
		"A.S.T.L.E.Y. OPERATING SYSTEM V1.987",
		"(C) ROLL LABORATORIES / BRANCH-03",
		"",
		"MEMORY CHECK ........... 4096K OK",
		"SOUND CORE ............. ONLINE",
		"SYNC TEST .............. PASSED",
		src,
		"PILOT .................. YOU",
		"",
		"ACTIVATION IN 3.. 2.. 1..",
	};
	int shown = t / 260 + 1;
	int n = sizeof lines / sizeof *lines;
	for (int i = 0; i < n && i < shown; i++)
		gfxText(fb, 8, 10 + i * 12, lines[i], i < 2 ? C_ORANGE : C_GREEN, 1);
	if (shown <= n && (in->frame & 16)) gfxRect(fb, 8, 10 + (shown - 1) * 12 + 9, 6, 2, C_GREEN);

	int pct = t * 100 / BOOT_MS;
	gfxFrame(fb, 8, 160, 240, 14, C_ORANGE);
	gfxRect(fb, 10, 162, 236 * pct / 100, 10, C_ORANGE);
	char buf[16];
	snprintf(buf, sizeof buf, "%3d%%", pct);
	gfxText(fb, 220, 148, buf, C_ORANGE, 1);
	gfxText(fb, 8, 148, "SYNCHRONISING", C_ORANGE, 1);
}

static void sceneTitle(u8 *fb, const SceneIn *in, u32 t, SceneOut *out) {
	gfxClear(fb, C_BLACK);
	// Two hard white flashes on entry, as cards cut in on a beat
	if (t < 70 || (t > 140 && t < 200)) { out->topInvert = true; return; }
	gfxStamp(fb, S_T_EPISODE01, 16, 16, C_WHITE);
	gfxStamp(fb, S_T_JP_TITLE, SCR_W - 16 - gfxStampW(S_T_JP_TITLE), 16, C_WHITE);
	gfxStamp(fb, S_T_NEVER, 16, 36, C_WHITE);
	int y = 36 + gfxStampH(S_T_NEVER) + 6;
	gfxStamp(fb, S_T_GENESIS, 16, y, C_WHITE);
	y += gfxStampH(S_T_GENESIS) + 6;
	gfxStamp(fb, S_T_RICKANGELION, 16, y, C_WHITE);
	if (t > 3000 && (in->frame & 32))
		gfxText(fb, SCR_W - 16 - 6 * 10, SCR_H - 12, "NOW ROLLING", C_DIMWHITE, 1);
}

static void sceneWords(u8 *fb, const SceneIn *in, u32 t, int variant, SceneOut *out) {
	static const int words[5] = { S_W_NEVER, S_W_GONNA, S_W_GIVE, S_W_YOU, S_W_UP };
	int b = t / BEAT_MS;
	gfxClear(fb, C_BLACK);
	if (b < 5) {
		u8 c = C_WHITE;
		if (variant) {
			// alternate inverted and red cards
			if (b & 1) out->topInvert = true;
			else if (b == 2) c = C_RED;
		}
		stampCentered(fb, words[b], SCR_H / 2, c);
	} else {
		// held "UP" with red strobe and a subtitle
		bool strobe = ((t / 66) & 1) && b == 5;
		if (strobe) gfxClear(fb, C_RED);
		stampCentered(fb, S_W_UP, SCR_H / 2 - 14, strobe ? C_BLACK : C_WHITE);
		stampCentered(fb, S_W_JP_GIVEUP, SCR_H - 24, strobe ? C_BLACK : C_RED);
	}
}

static void hexField(u8 *fb, u32 t, u8 lit, u8 dim) {
	const int r = 17;
	int phase = t / 90;
	for (int col = -1; col < 12; col++) {
		for (int row = -1; row < 8; row++) {
			int cx = col * 26;
			int cy = row * 30 + ((col & 1) ? 15 : 0);
			bool on = ((col + row * 2 + phase) % 7) == 0 || ((col * 3 + row + phase / 2) % 11) == 0;
			gfxHex(fb, cx, cy, r - 1, on ? lit : dim);
			gfxHex(fb, cx, cy, r - 4, C_BLACK);
			if (on) gfxStamp(fb, S_L_ROLL, cx - gfxStampW(S_L_ROLL) / 2, cy - 4, lit);
		}
	}
}

static void sceneWarning(u8 *fb, const SceneIn *in, u32 t, SceneOut *out) {
	gfxClear(fb, C_BLACK);
	hexField(fb, t, C_RED, C_DKRED);
	// central banner
	gfxRect(fb, 0, 40, SCR_W, 112, C_BLACK);
	gfxHazard(fb, 40, 6, in->frame);
	gfxHazard(fb, 146, 6, -(int)in->frame);
	bool blink = (t / (BEAT_MS / 2)) & 1;
	stampCentered(fb, S_WARNING, 78, blink ? C_RED : C_ORANGE);
	stampCentered(fb, S_PATTERN, 112, C_WHITE);
	if (blink) stampCentered(fb, S_ROLL_DETECTED, 131, C_ORANGE);
	out->botRed = blink;
}

static void sceneEpisode(u8 *fb, u32 t, int index, SceneOut *out) {
	static const int cards[5][4] = {
		{ S_E_02, S_E_02A, S_E_02B, -1 },
		{ S_E_03, S_E_03A, S_E_03B, S_E_03C },
		{ S_E_04, S_E_04A, S_E_04B, S_E_04C },
		{ S_E_05, S_E_05A, S_E_05B, S_E_05C },
		{ S_E_26, S_E_26A, S_E_26B, S_E_26C },
	};
	const int *c = cards[index % 5];
	gfxClear(fb, C_BLACK);
	if (t < 60) { out->topInvert = true; return; }
	titleCard(fb, c, c[3] < 0 ? 3 : 4, C_WHITE);
}

static int isin(int deg) {   // sine * 256, cheap integer approximation
	deg %= 360;
	if (deg < 0) deg += 360;
	int sgn = 1;
	if (deg >= 180) { deg -= 180; sgn = -1; }
	// Bhaskara I approximation
	int num = 4 * deg * (180 - deg);
	return sgn * (num * 256 / (40500 - deg * (180 - deg)));
}

static void sceneTarget(u8 *fb, const SceneIn *in, u32 t) {
	gfxClear(fb, C_BLACK);
	const int cx = 128, cy = 96;
	for (int x = 0; x < SCR_W; x += 16) gfxVLine(fb, x, 0, SCR_H, C_DKGREEN);
	for (int y = 0; y < SCR_H; y += 16) gfxHLine(fb, 0, y, SCR_W, C_DKGREEN);
	gfxCircle(fb, cx, cy, 30, C_GREEN);
	gfxCircle(fb, cx, cy, 60, C_GREEN);
	gfxCircle(fb, cx, cy, 88, C_DKGREEN);
	gfxHLine(fb, cx - 100, cy, 200, C_GREEN);
	gfxVLine(fb, cx, cy - 90, 180, C_GREEN);
	int a = t * 360 / 1600;
	gfxLine(fb, cx, cy, cx + isin(a + 90) * 88 / 256, cy + isin(a) * 88 / 256, C_LIME);

	// closing lock-on box
	int size = 120 - (int)t * 90 / 2400;
	if (size < 30) size = 30;
	bool locked = size == 30;
	u8 bc = locked ? C_RED : C_ORANGE;
	int x0 = cx - size, y0 = cy - size * 3 / 4, w = size * 2, h = size * 3 / 2;
	gfxRect(fb, x0, y0, 12, 2, bc); gfxRect(fb, x0, y0, 2, 12, bc);
	gfxRect(fb, x0 + w - 12, y0, 12, 2, bc); gfxRect(fb, x0 + w - 2, y0, 2, 12, bc);
	gfxRect(fb, x0, y0 + h - 2, 12, 2, bc); gfxRect(fb, x0, y0 + h - 12, 2, 12, bc);
	gfxRect(fb, x0 + w - 12, y0 + h - 2, 12, 2, bc); gfxRect(fb, x0 + w - 2, y0 + h - 12, 2, 12, bc);

	char buf[40];
	int dist = locked ? 3 : 3 + (size - 30) * 4;
	snprintf(buf, sizeof buf, "DIST %d.%d M", dist / 10, dist % 10);
	gfxText(fb, 6, 6, buf, C_GREEN, 1);
	snprintf(buf, sizeof buf, "BRG %03d", (a % 360 + 360) % 360);
	gfxText(fb, 6, 18, buf, C_GREEN, 1);
	gfxText(fb, SCR_W - 6 - 6 * 9, 6, "MODE:ROLL", C_GREEN, 1);
	if (locked) {
		if ((t / 133) & 1) stampCentered(fb, S_TARGET, 22, C_RED);
		gfxRect(fb, cx - gfxStampW(S_TARGET_YOU) / 2 - 6, 150, gfxStampW(S_TARGET_YOU) + 12, 36, C_BLACK);
		stampCentered(fb, S_TARGET_YOU, 168, C_RED);
	} else {
		gfxText(fb, 6, SCR_H - 14, "ACQUIRING TARGET...", C_ORANGE, 1);
	}
	(void)in;
}

static void sceneCongrats(u8 *fb, u32 t, SceneOut *out) {
	gfxClear(fb, C_BLACK);
	out->topInvert = true;   // black on white
	stampCentered(fb, S_CONGRATS, 72, C_WHITE);
	if (t > 900) stampCentered(fb, S_ROLLED, 110, C_WHITE);
	if (t > 1800) stampCentered(fb, S_JP_CONGRATS, 140, C_RED);
}

static void sceneError(u8 *fb, const SceneIn *in, SceneOut *out) {
	static const int c[3] = { S_E_00, S_ERR_A, S_ERR_B };
	gfxClear(fb, C_BLACK);
	titleCard(fb, c, 3, (in->frame & 32) ? C_RED : C_WHITE);
	(void)out;
}

void drawTop(u8 *fb, const SceneIn *in, SceneOut *out) {
	u32 t;
	int idx;
	switch (sceneAt(in, &t, &idx)) {
	case SC_BOOT: sceneBoot(fb, in, t); break;
	case SC_TITLE: sceneTitle(fb, in, t, out); break;
	case SC_WORDS: sceneWords(fb, in, t, 0, out); break;
	case SC_WORDS2: sceneWords(fb, in, t, 1, out); break;
	case SC_WARNING: sceneWarning(fb, in, t, out); break;
	case SC_EPISODE: sceneEpisode(fb, t, idx, out); break;
	case SC_TARGET: sceneTarget(fb, in, t); break;
	case SC_CONGRATS: sceneCongrats(fb, t, out); break;
	default: sceneError(fb, in, out); break;
	}
}

// ---------------------------------------------------------------- bottom HUD

static void bottomError(u8 *fb, const SceneIn *in) {
	gfxText(fb, 10, 20, "NO SONG FOUND.", C_RED, 2);
	char buf[48];
	snprintf(buf, sizeof buf, "REASON: %.32s", in->err);
	gfxText(fb, 10, 46, buf, C_ORANGE, 1);
	const char *lines[] = {
		"PUT A PCM .WAV FILE NAMED",
		"  rickroll.wav",
		"IN THE ROOT OF YOUR SD CARD,",
		"OR REBUILD THE ROM WITH",
		"  ./build.sh your_song.mp3",
		"SEE README.md",
	};
	for (int i = 0; i < 6; i++) gfxText(fb, 10, 66 + i * 14, lines[i], C_GREEN, 1);
}

// waveform scale: follow the loudest recent sample so quiet passages still move
static int scopeRange(const SceneIn *in) {
	int peak = 2500;
	for (int i = 0; i < SCOPE_N; i++) {
		int v = in->scope[i] < 0 ? -in->scope[i] : in->scope[i];
		if (v > peak) peak = v;
	}
	return peak + peak / 8;
}

// Lower half when a music video is present: video on the left, compact gauges on the right
static void bottomVideoPanel(u8 *fb, const SceneIn *in, int sync, const char *syncText) {
	const int vx = 8, vy = 78;
	gfxFrame(fb, vx - 1, vy - 1, in->videoW + 2, in->videoH + 2, C_GREEN);
	gfxBlit(fb, vx, vy, in->videoW, in->videoH, in->video);
	if (in->frame & 32) {
		int lx = vx + in->videoW - 30;
		gfxRect(fb, lx - 2, vy + 2, 30, 11, C_BLACK);
		gfxRect(fb, lx, vy + 5, 4, 4, C_RED);
		gfxText(fb, lx + 6, vy + 2, "LIVE", C_RED, 1);
	}

	const int px = vx + in->videoW + 8, pw = SCR_W - 6 - px;
	gfxStamp(fb, S_L_SYNC, px, 79, C_GREEN);
	gfxText(fb, px, 91, syncText, C_GREEN, 1);
	gfxFrame(fb, px, 104, pw, 9, C_DKGREEN);
	gfxRect(fb, px + 2, 106, (pw - 4) * sync / 4000, 5, C_GREEN);

	// mini oscilloscope
	int range = scopeRange(in);
	const int sy = 118, sh = 34;
	for (int i = 0; i <= pw; i += 16) gfxVLine(fb, px + i, sy, sh, C_DKGREEN);
	gfxHLine(fb, px, sy + sh / 2, pw, C_DKGREEN);
	gfxFrame(fb, px, sy, pw + 1, sh + 1, C_GREEN);
	int prev = sy + sh / 2;
	for (int i = 0; i < pw; i++) {
		int v = in->scope[i * SCOPE_N / pw] * (sh / 2 - 2) / range;
		if (v > sh / 2 - 2) v = sh / 2 - 2;
		if (v < -(sh / 2 - 2)) v = -(sh / 2 - 2);
		int py = sy + sh / 2 - v;
		gfxLine(fb, px + i, prev, px + i + 1, py, C_LIME);
		prev = py;
	}

	// hex alarms
	int beat = in->t / BEAT_MS;
	for (int i = 0; i < 3; i++) {
		int cx = px + 14 + i * (pw - 28) / 2, cy = 167;
		bool lit = i == beat % 3;
		gfxHex(fb, cx, cy, 12, lit ? C_RED : C_DKRED);
		gfxHex(fb, cx, cy, 10, lit ? C_RED : C_BLACK);
		gfxStamp(fb, S_L_ROLL, cx - gfxStampW(S_L_ROLL) / 2, cy - gfxStampH(S_L_ROLL) / 2, lit ? C_BLACK : C_RED);
	}
}

void drawBottom(u8 *fb, const SceneIn *in, SceneOut *out) {
	gfxClear(fb, C_BLACK);
	gfxHazard(fb, 0, 10, in->frame);
	gfxHazard(fb, SCR_H - 10, 10, -(int)in->frame);
	if (!in->audioOk) { bottomError(fb, in); return; }

	// countdown timer
	u32 rem = in->len > in->t ? in->len - in->t : 0;
	int mm = rem / 60000 % 100, ss = rem / 1000 % 60, cc = rem / 10 % 100;
	gfxStamp(fb, S_L_TIME, 10, 15, C_ORANGE);
	u8 on = rem < 30000 && (in->frame & 16) ? C_RED : C_ORANGE;
	const int y = 28, w = 24, h = 40, th = 5;
	int x = 10;
	gfxSeg7(fb, x, y, w, h, th, mm / 10, on, C_DKORANGE); x += w + 6;
	gfxSeg7(fb, x, y, w, h, th, mm % 10, on, C_DKORANGE); x += w + 4;
	gfxRect(fb, x, y + 10, 4, 4, on); gfxRect(fb, x, y + 26, 4, 4, on); x += 8;
	gfxSeg7(fb, x, y, w, h, th, ss / 10, on, C_DKORANGE); x += w + 6;
	gfxSeg7(fb, x, y, w, h, th, ss % 10, on, C_DKORANGE); x += w + 4;
	gfxRect(fb, x, y + 22, 4, 4, on); gfxRect(fb, x, y + 34, 4, 4, on); x += 8;
	gfxSeg7(fb, x, y + 12, 17, 28, 4, cc / 10, on, C_DKORANGE); x += 17 + 4;
	gfxSeg7(fb, x, y + 12, 17, 28, 4, cc % 10, on, C_DKORANGE);

	// speaker indicator
	gfxStamp(fb, S_L_SPEAKER, 196, 15, C_ORANGE);
	gfxRect(fb, 196, 28, 52, 15, C_ORANGE);
	gfxStamp(fb, S_L_INTERNAL, 222 - gfxStampW(S_L_INTERNAL) / 2, 32, C_BLACK);
	gfxFrame(fb, 196, 48, 52, 15, C_DKORANGE);
	gfxStamp(fb, S_L_EXTERNAL, 222 - gfxStampW(S_L_EXTERNAL) / 2, 52, C_DKORANGE);

	// sync ratio
	gfxHLine(fb, 6, 74, SCR_W - 12, C_DKORANGE);
	u32 secs = in->t / 1000;
	int sync = 400 + (int)secs * 30 / 10;   // tenths of a percent, rising
	if (sync > 4000) sync = 4000;
	sync += (in->frame * 7) % 9;
	char buf[24];
	snprintf(buf, sizeof buf, "%3d.%d%%", sync / 10, sync % 10);
	if (in->video) { bottomVideoPanel(fb, in, sync, buf); return; }
	gfxStamp(fb, S_L_SYNC, 10, 80, C_GREEN);
	gfxText(fb, 78, 79, buf, C_GREEN, 1);
	int bx = 130, bw = 118;
	gfxFrame(fb, bx, 79, bw, 10, C_DKGREEN);
	gfxRect(fb, bx + 2, 81, (bw - 4) * sync / 4000, 6, C_GREEN);
	for (int i = 1; i < 4; i++) gfxVLine(fb, bx + bw * i / 4, 77, 2, C_GREEN);

	// oscilloscope
	int range = scopeRange(in);
	const int sx = 8, sy = 94, sw = 240, sh = 56;
	for (int i = 0; i <= sw; i += 20) gfxVLine(fb, sx + i, sy, sh, C_DKGREEN);
	for (int j = 0; j <= sh; j += 14) gfxHLine(fb, sx, sy + j, sw, C_DKGREEN);
	gfxFrame(fb, sx, sy, sw + 1, sh + 1, C_GREEN);
	gfxStamp(fb, S_L_WAVE, sx + 3, sy + 3, C_GREEN);
	int prev = sy + sh / 2;
	for (int i = 0; i < SCOPE_N && i < sw; i++) {
		int v = in->scope[i] * (sh / 2 - 2) / range;
		if (v > sh / 2 - 2) v = sh / 2 - 2;
		if (v < -(sh / 2 - 2)) v = -(sh / 2 - 2);
		int py = sy + sh / 2 - v;
		gfxLine(fb, sx + i, prev, sx + i + 1, py, C_LIME);
		prev = py;
	}

	// hex alarm row
	int beat = in->t / BEAT_MS;
	for (int i = 0; i < 7; i++) {
		int cx = 22 + i * 35, cy = 166;
		bool lit = (i == beat % 7) || (i == 6 - beat % 7);
		gfxHex(fb, cx, cy, 13, lit ? C_RED : C_DKRED);
		gfxHex(fb, cx, cy, 11, lit ? C_RED : C_BLACK);
		gfxStamp(fb, S_L_ROLL, cx - gfxStampW(S_L_ROLL) / 2, cy - gfxStampH(S_L_ROLL) / 2, lit ? C_BLACK : C_RED);
	}
	(void)out;
}
