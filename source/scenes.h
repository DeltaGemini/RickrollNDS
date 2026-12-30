#pragma once
#include "gfx.h"

#define SCOPE_N 240

typedef struct {
	u32 t;           // ms into the song (or since boot when there is no audio)
	u32 len;         // song length in ms
	u32 frame;       // video frame counter
	bool audioOk;
	const char *src; // where the song was loaded from
	const char *err; // why it was not
	s16 scope[SCOPE_N];
	const u8 *video; // current music-video frame, or NULL
	int videoW, videoH;
} SceneIn;

typedef struct {
	bool topInvert, topRed, botRed;
} SceneOut;

void drawTop(u8 *fb, const SceneIn *in, SceneOut *out);
void drawBottom(u8 *fb, const SceneIn *in, SceneOut *out);
