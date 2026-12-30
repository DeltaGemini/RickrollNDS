#include <stdio.h>
#include <string.h>
#include <filesystem.h>
#include <fat.h>
#include <maxmod9.h>
#include "audio.h"

#define MAX_STREAM_RATE 32000
#define RAW_BUF 8192
#define SCOPE_LEN 512

static FILE *wavFile;
static u32 dataStart, dataLen, dataPos;
static int channels, bits, srcRate, outRate, frameBytes;
static u32 step;        // 16.16 source frames per output frame
static u32 frac;
static s16 cur[2], nxt[2];

static u8 rawBuf[RAW_BUF];
static int rawPos, rawLen;

static volatile u32 srcFrames;  // frames consumed in the current pass
static volatile u32 loops;
static s16 scope[SCOPE_LEN];
static volatile int scopeHead;

static bool streaming;
static const char *errMsg = "";
static const char *srcName = "";

static u32 rd32(const u8 *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
static u16 rd16(const u8 *p) { return p[0] | (p[1] << 8); }

static bool openWav(const char *path) {
	FILE *f = fopen(path, "rb");
	if (!f) return false;

	u8 hdr[12];
	if (fread(hdr, 1, 12, f) != 12 || memcmp(hdr, "RIFF", 4) || memcmp(hdr + 8, "WAVE", 4)) {
		errMsg = "file is not a WAV";
		fclose(f);
		return false;
	}
	bool haveFmt = false;
	int fmtTag = 0;
	for (;;) {
		u8 ch[8];
		if (fread(ch, 1, 8, f) != 8) break;
		u32 len = rd32(ch + 4);
		if (!memcmp(ch, "fmt ", 4)) {
			u8 fmt[40] = {0};
			u32 n = len < sizeof fmt ? len : sizeof fmt;
			if (fread(fmt, 1, n, f) != n) break;
			if (len > n) fseek(f, len - n, SEEK_CUR);
			if (len & 1) fseek(f, 1, SEEK_CUR);
			fmtTag = rd16(fmt);
			if (fmtTag == 0xFFFE && n >= 26) fmtTag = rd16(fmt + 24);  // WAVE_FORMAT_EXTENSIBLE
			channels = rd16(fmt + 2);
			srcRate = rd32(fmt + 4);
			bits = rd16(fmt + 14);
			haveFmt = true;
		} else if (!memcmp(ch, "data", 4)) {
			dataStart = ftell(f);
			dataLen = len;
			if (!haveFmt) break;
			if (fmtTag != 1 || (bits != 8 && bits != 16) || channels < 1 || channels > 2 ||
				srcRate < 4000 || srcRate > 96000) {
				errMsg = "WAV must be 8/16-bit PCM, mono/stereo";
				fclose(f);
				return false;
			}
			frameBytes = channels * bits / 8;
			dataLen -= dataLen % frameBytes;
			if (dataLen == 0) break;
			wavFile = f;
			return true;
		} else {
			fseek(f, len + (len & 1), SEEK_CUR);
		}
	}
	errMsg = "WAV has no audio data";
	fclose(f);
	return false;
}

static void rewindData(void) {
	fseek(wavFile, dataStart, SEEK_SET);
	dataPos = 0;
	rawPos = rawLen = 0;
}

static void readFrame(s16 *out) {
	if (rawPos + frameBytes > rawLen) {
		if (dataPos >= dataLen) {
			rewindData();
			srcFrames = 0;
			loops++;
		}
		u32 want = dataLen - dataPos;
		if (want > RAW_BUF) want = RAW_BUF - (RAW_BUF % frameBytes);
		rawLen = fread(rawBuf, 1, want, wavFile);
		rawPos = 0;
		dataPos += rawLen;
		if (rawLen < frameBytes) {   // read error: emit silence, retry from start
			out[0] = out[1] = 0;
			dataPos = dataLen;
			rawLen = 0;
			return;
		}
	}
	const u8 *p = rawBuf + rawPos;
	rawPos += frameBytes;
	if (bits == 16) {
		out[0] = (s16)rd16(p);
		out[1] = channels == 2 ? (s16)rd16(p + 2) : out[0];
	} else {
		out[0] = (p[0] - 128) << 8;
		out[1] = channels == 2 ? (p[1] - 128) << 8 : out[0];
	}
	srcFrames++;
}

static mm_word onStream(mm_word length, mm_addr dest, mm_stream_formats format) {
	s16 *o = dest;
	int head = scopeHead;
	for (mm_word i = 0; i < length; i++) {
		int l = cur[0] + (((nxt[0] - cur[0]) * (int)(frac >> 2)) >> 14);
		int r = cur[1] + (((nxt[1] - cur[1]) * (int)(frac >> 2)) >> 14);
		*o++ = l;
		if (channels == 2) *o++ = r;
		if ((i & 1) == 0) {
			scope[head] = (l + r) >> 1;
			head = (head + 1) & (SCOPE_LEN - 1);
		}
		frac += step;
		while (frac >= 0x10000) {
			frac -= 0x10000;
			cur[0] = nxt[0]; cur[1] = nxt[1];
			readFrame(nxt);
		}
	}
	scopeHead = head;
	return length;
}

static bool tryOpen(const char *path) {
	if (openWav(path)) {
		srcName = path;
		return true;
	}
	return false;
}

bool audioStart(void) {
	static const char *const sdPaths[] = {
		"/rickroll.wav", "/never.wav", "/music/rickroll.wav", "/rickroll/rickroll.wav",
		"sd:/rickroll.wav", "fat:/rickroll.wav",
	};
	errMsg = "no rickroll.wav found";
	bool found = false;

	if (nitroFSInit(NULL)) found = tryOpen("nitro:/song.wav");
	if (!found && fatInitDefault()) {
		for (unsigned i = 0; i < sizeof sdPaths / sizeof *sdPaths && !found; i++)
			found = tryOpen(sdPaths[i]);
	}
	if (!found) return false;

	outRate = srcRate > MAX_STREAM_RATE ? MAX_STREAM_RATE : srcRate;
	step = (u32)(((u64)srcRate << 16) / outRate);
	rewindData();
	readFrame(cur);
	readFrame(nxt);
	srcFrames = 0;
	frac = 0;

	mm_ds_system sys = {0};
	mmInit(&sys);

	mm_stream s = {0};
	s.sampling_rate = outRate;
	s.buffer_length = 6144;
	s.callback = onStream;
	s.format = channels == 2 ? MM_STREAM_16BIT_STEREO : MM_STREAM_16BIT_MONO;
	s.manual = 1;   // filled from the main loop via audioUpdate()
	mmStreamOpen(&s);
	streaming = true;
	return true;
}

void audioUpdate(void) {
	if (streaming) mmStreamUpdate();
}

const char *audioError(void) { return errMsg; }
const char *audioSource(void) { return srcName; }

u32 audioPosMs(void) { return srcRate ? (u32)((u64)srcFrames * 1000 / srcRate) : 0; }
u32 audioLengthMs(void) { return srcRate ? (u32)((u64)(dataLen / frameBytes) * 1000 / srcRate) : 0; }
u32 audioLoops(void) { return loops; }

void audioScope(s16 *out, int n) {
	int h = scopeHead;
	for (int i = 0; i < n; i++) out[i] = scope[(h - n + i) & (SCOPE_LEN - 1)];
}
