#pragma once
#include <nds.h>

// Raw paletted video made by tools/make_video.py ("RVID" file).
// Its colours use palette entries VIDEO_PAL_BASE and up, leaving the HUD colours alone.
#define VIDEO_PAL_BASE 16

bool videoOpen(void);                 // nitro:/video.rvid, then rickroll.rvid on the SD card
void videoLoadPalette(u16 *pal);      // copy the video's colours into a BG palette
void videoSeekMs(u32 ms);             // read the frame for this song position
const u8 *videoFrame(void);
int videoWidth(void);
int videoHeight(void);
