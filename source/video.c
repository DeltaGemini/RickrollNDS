#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"
#include "video.h"

static FILE *vf;
static int w, h, fps100, ncolors;
static u32 frames, dataStart, frameBytes;
static u16 palette[256 - VIDEO_PAL_BASE];
static u8 *frame;
static s32 curFrame = -1;

static u32 rd32(const u8 *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static u16 rd16(const u8 *p) { return p[0] | (p[1] << 8); }

bool videoOpen(void) {
	static const char *const sdPaths[] = {
		"/rickroll.rvid", "/music/rickroll.rvid", "/rickroll/rickroll.rvid",
	};
	const char *path;
	vf = storageOpen("video.rvid", sdPaths, sizeof sdPaths / sizeof *sdPaths, &path);
	if (!vf) return false;

	u8 hdr[16];
	if (fread(hdr, 1, 16, vf) != 16 || memcmp(hdr, "RVID", 4)) goto fail;
	w = rd16(hdr + 4);
	h = rd16(hdr + 6);
	fps100 = rd16(hdr + 8);
	ncolors = rd16(hdr + 10);
	frames = rd32(hdr + 12);
	if (w < 8 || h < 8 || w > 256 || h > 192 || fps100 < 100 || frames == 0 ||
		ncolors < 1 || ncolors > 256 - VIDEO_PAL_BASE)
		goto fail;
	u8 pal[2 * (256 - VIDEO_PAL_BASE)];
	if (fread(pal, 2, ncolors, vf) != (size_t)ncolors) goto fail;
	for (int i = 0; i < ncolors; i++) palette[i] = rd16(pal + i * 2);
	frameBytes = w * h;
	dataStart = 16 + 2 * ncolors;
	frame = malloc(frameBytes);
	if (!frame) goto fail;
	memset(frame, VIDEO_PAL_BASE, frameBytes);
	return true;

fail:
	fclose(vf);
	vf = NULL;
	return false;
}

void videoLoadPalette(u16 *pal) {
	for (int i = 0; i < ncolors; i++) pal[VIDEO_PAL_BASE + i] = palette[i];
}

void videoSeekMs(u32 ms) {
	if (!vf) return;
	s32 idx = (s32)((u64)ms * fps100 / 100000);
	if (idx >= (s32)frames) idx = frames - 1;
	if (idx == curFrame) return;
	if (idx != curFrame + 1) fseek(vf, dataStart + (u32)idx * frameBytes, SEEK_SET);
	if (fread(frame, 1, frameBytes, vf) != frameBytes) {
		curFrame = -1;   // force a seek next time
		return;
	}
	curFrame = idx;
}

const u8 *videoFrame(void) { return vf ? frame : NULL; }
int videoWidth(void) { return w; }
int videoHeight(void) { return h; }
