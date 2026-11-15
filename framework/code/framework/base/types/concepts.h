// ----------------------------------------------------------------
// File: concepts.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <type_traits>

// ----------------------------------------------------------------
// Namespace:	FConcept
// Description:	N/A
// ----------------------------------------------------------------
namespace FConcept
{
	template<typename T> concept Integral = std::is_integral_v<T>;
	template<typename T> concept Unsigned = std::is_unsigned_v<T>;
	template<typename T, typename... TArgs> concept Predicate = std::is_invocable_r_v<bool, T, TArgs...>;
}
