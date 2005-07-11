// ----------------------------------------------------------------
// File: instance.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "instance.h"

using namespace NFW;

template <typename T> T* TInstancePtr<T>::ms_pInstance = 0;
