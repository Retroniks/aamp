// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: atomic.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>

// int32
int32 FAtomicAdd(int32& rDst, int32 Add);
int32 FAtomicSub(int32& rDst, int32 Sub);
int32 FAtomicExchange(int32& rDst, int32 Val);
int32 FAtomicIncrement(int32& rDst);
int32 FAtomicDecrement(int32& rDst);
int32 FAtomicCompareExchange(int32& rDst, int32 Cmp, int32 Val);

// uint32
uint32 FAtomicAdd(uint32& rDst, uint32 Add);
uint32 FAtomicSub(uint32& rDst, uint32 Sub);
uint32 FAtomicExchange(uint32& rDst, uint32 Val);
uint32 FAtomicIncrement(uint32& rDst);
uint32 FAtomicDecrement(uint32& rDst);
uint32 FAtomicCompareExchange(uint32& rDst, uint32 Cmp, uint32 Val);

// void*
void* FAtomicExchange(void*& rDst, void* Val);
void* FAtomicCompareExchange(void*& rDst, void* Cmp, void* Val);
