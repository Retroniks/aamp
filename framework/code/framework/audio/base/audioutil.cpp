// ----------------------------------------------------------------
// File: audioutil.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "audioutil.h"

const float32 FAudioUtil::ms_Silence_dB = -200.0f;
const float32 FAudioUtil::ms_Silence_Linear = FAudioUtil::ConvertdB2Linear(FAudioUtil::ms_Silence_dB);
