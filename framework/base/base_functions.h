// ----------------------------------------------------------------
// File: base_functions.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

// Min of two values
template <typename T0, typename T1> F_FORCEINLINE T0 FMin(T0 x, T1 y) { return (x <= y ? x : y); }
// Min of two values
template <typename T0, typename T1> F_FORCEINLINE T0 FMax(T0 x, T1 y) { return (x >= y ? x : y); }
// Min of three values
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMin(T0 x, T1 y, T2 z) { return FMin(FMin(x, y), z); }
// Min of three values
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FMax(T0 x, T1 y, T2 z) { return FMax(FMax(x, y), z); }

// Clamp value to the specified range
template <typename T0, typename T1, typename T2> F_FORCEINLINE T0 FClamp(T0 Value, T1 Min, T2 Max) { return Value < Min ? Min : (Value > Max ? Max : Value); }
// Clamp value to the range [0,1]
template <typename T> F_FORCEINLINE T FClamp01(T Value) { return Value < (T)0 ? (T)0 : (Value > (T)1 ? (T)1 : Value); }

// Align value to nearest greater multiple of Alignment
template <typename T> F_FORCEINLINE T FAlignUp(T Value, int Alignment) { return (Value + (Alignment-1)) & ~(Alignment-1); }
// Align value to nearest lesser multiple of Alignment
template <typename T> F_FORCEINLINE T FAlignDown(T Value, int Alignment) { return Value & ~(Alignment-1); }

// Swap two values
template <typename T> F_FORCEINLINE void FSwap(T& a, T& b) { T c = a; a = b; b = c; }
