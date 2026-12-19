/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef HPCOS_PAUSE_H
#define HPCOS_PAUSE_H
#include <stdint.h>
void hpcos_pause_pad(uint32_t port, uint32_t state);   /* after XInputGetState: Start for the settings menu's pause */
#endif
