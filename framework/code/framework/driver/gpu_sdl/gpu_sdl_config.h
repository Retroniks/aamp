// ----------------------------------------------------------------
// File: gpu_sdl_config.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

// Number of frames rendered in parallel. SDL GPU submits one pass at a time with no multi-frame pipelining, so 1 frame in flight
inline constexpr int F_SDL_FRAMES_IN_FLIGHT = 1;
