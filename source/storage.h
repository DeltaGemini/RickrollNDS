#pragma once
#include <stdio.h>
#include <stdbool.h>

// Mounts NitroFS (files built into the ROM) and the SD card, once.
void storageInit(void);
// Opens the first file that exists: nitro:/<romName>, then each SD path.
FILE *storageOpen(const char *romName, const char *const *sdPaths, int nSd, const char **openedPath);
