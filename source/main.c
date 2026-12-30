// RICKANGELION - a Nintendo DS "game" that only plays one song.
#include <nds.h>
#include <string.h>
#include "audio.h"
#include "scenes.h"
#include "video.h"

static u8 topBuf[SCR_W * SCR_H] __attribute__((aligned(32)));
static u8 botBuf[SCR_W * SCR_H] __attribute__((aligned(32)));

int main(void) {
	videoSetMode(MODE_5_2D);
	videoSetModeSub(MODE_5_2D);
	vramSetBankA(VRAM_A_MAIN_BG);
	vramSetBankC(VRAM_C_SUB_BG);
	int bgTop = bgInit(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
	int bgBot = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
	u16 *vTop = bgGetGfxPtr(bgTop);
	u16 *vBot = bgGetGfxPtr(bgBot);
	lcdMainOnTop();

	// black screens while the file system comes up
	gfxSetPalette(BG_PALETTE, false, false);
	gfxSetPalette(BG_PALETTE_SUB, false, false);
	gfxClear(topBuf, C_BLACK);
	DC_FlushRange(topBuf, sizeof topBuf);
	dmaCopyWords(3, topBuf, vTop, sizeof topBuf);
	dmaCopyWords(3, topBuf, vBot, sizeof topBuf);

	SceneIn in;
	memset(&in, 0, sizeof in);
	in.audioOk = audioStart();
	in.src = audioSource();
	in.err = audioError();
	in.len = audioLengthMs();
	if (in.audioOk && videoOpen()) {
		in.videoW = videoWidth();
		in.videoH = videoHeight();
		videoLoadPalette(BG_PALETTE_SUB);
	}

	while (pmMainLoop()) {
		if (in.audioOk) {
			in.t = audioPosMs();
			audioScope(in.scope, SCOPE_N);
			videoSeekMs(in.t);
			in.video = videoFrame();
		} else {
			in.t = in.frame * 1000 / 60;
		}

		SceneOut out = { false, false, false };
		audioUpdate();
		drawTop(topBuf, &in, &out);
		audioUpdate();
		drawBottom(botBuf, &in, &out);
		audioUpdate();
		DC_FlushRange(topBuf, sizeof topBuf);
		DC_FlushRange(botBuf, sizeof botBuf);

		swiWaitForVBlank();
		gfxSetPalette(BG_PALETTE, out.topInvert, out.topRed);
		gfxSetPalette(BG_PALETTE_SUB, false, out.botRed);
		dmaCopyWords(3, topBuf, vTop, sizeof topBuf);
		dmaCopyWords(3, botBuf, vBot, sizeof botBuf);
		audioUpdate();
		in.frame++;
	}
	return 0;
}
