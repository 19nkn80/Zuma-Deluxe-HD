
/* by carstene1ns, 2026 - under the same license as miniaudio (PD/MIT-0) */

/* This implements a backend for miniaudio based on SDL2 */

#ifndef miniaudio_sdl_driver_h
#define miniaudio_sdl_driver_h

#include "miniaudio.h"

ma_result miniaudio_sdl_driver_init(ma_engine *e);
void miniaudio_sdl_driver_uninit();

#endif
