// SPDX-License-Identifier: BSD-3-Clause
/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */
#include <stdio.h>
#include <string.h>
#include "oscompat.h"

#ifdef _WIN32

#include <stdlib.h>

void timeradd(const struct timeval *a, const struct timeval *b, struct timeval *result)
{
	result->tv_sec = a->tv_sec + b->tv_sec;
	result->tv_usec = a->tv_usec + b->tv_usec;
	if (result->tv_usec >= 1000000) {
		result->tv_sec += 1;
		result->tv_usec -= 1000000;
	}
}

#endif /* _WIN32 */

/**
 * qdl_detect_wsl() - detect whether QDL is running inside WSL
 *
 * Reads /proc/version on Linux and looks for the "microsoft" or "wsl"
 * substrings injected by the WSL kernel. Returns false on all non-Linux
 * platforms.
 *
 * Returns: true if running under WSL, false otherwise.
 */
bool qdl_detect_wsl(void)
{
#ifdef __linux__
	FILE *f = fopen("/proc/version", "r");
	char buf[256];
	size_t i;
	bool wsl;

	if (!f)
		return false;
	if (!fgets(buf, sizeof(buf), f)) {
		fclose(f);
		return false;
	}
	for (i = 0; buf[i]; i++)
		buf[i] = (char)tolower((unsigned char)buf[i]);
	wsl = strstr(buf, "microsoft") || strstr(buf, "wsl");
	fclose(f);
	return wsl;
#else
	return false;
#endif
}
