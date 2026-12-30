#include <filesystem.h>
#include <fat.h>
#include "storage.h"

static bool inited, nitroOk, fatOk;

void storageInit(void) {
	if (inited) return;
	inited = true;
	nitroOk = nitroFSInit(NULL);
	fatOk = fatInitDefault();
}

FILE *storageOpen(const char *romName, const char *const *sdPaths, int nSd, const char **openedPath) {
	static char nitroPath[64];
	storageInit();
	if (nitroOk && romName) {
		snprintf(nitroPath, sizeof nitroPath, "nitro:/%s", romName);
		FILE *f = fopen(nitroPath, "rb");
		if (f) { *openedPath = nitroPath; return f; }
	}
	if (fatOk) {
		for (int i = 0; i < nSd; i++) {
			FILE *f = fopen(sdPaths[i], "rb");
			if (f) { *openedPath = sdPaths[i]; return f; }
		}
	}
	return NULL;
}
