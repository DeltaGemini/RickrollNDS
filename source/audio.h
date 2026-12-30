#pragma once
#include <nds.h>

// Finds a WAV (in the ROM's NitroFS or on the SD card) and starts streaming it.
// Returns false if nothing playable was found; audioError() then says why.
bool audioStart(void);
void audioUpdate(void);     // call several times per frame
const char *audioError(void);
const char *audioSource(void);

u32 audioPosMs(void);        // position within the current pass of the song
u32 audioLengthMs(void);
u32 audioLoops(void);        // how many times the song has wrapped around
void audioScope(s16 *out, int n);   // most recent n mono samples
