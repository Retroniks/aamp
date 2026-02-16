// ----------------------------------------------------------------
// File: hash.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/string.h>
#include <framework/base/container/staticstring.h>

// ----------------------------------------------------------------
// Namespace:	FHashInternal
// Description: XXH3 64-bit constexpr implementation
// ----------------------------------------------------------------
namespace FHashInternal
{
    inline constexpr uint32 swap32(uint32 x) noexcept {
        return ((x << 24) & 0xff000000) | ((x << 8) & 0x00ff0000) |
            ((x >> 8) & 0x0000ff00) | ((x >> 24) & 0x000000ff);
    }

    template <typename T>
    inline constexpr uint32 readLE32(const T* ptr) noexcept {
        return uint8(ptr[0]) | uint32(uint8(ptr[1])) << 8 |
            uint32(uint8(ptr[2])) << 16 | uint32(uint8(ptr[3])) << 24;
    }

    inline constexpr uint64 swap64(uint64 x) noexcept {
        return ((x << 56) & 0xff00000000000000ULL) |
            ((x << 40) & 0x00ff000000000000ULL) |
            ((x << 24) & 0x0000ff0000000000ULL) |
            ((x << 8) & 0x000000ff00000000ULL) |
            ((x >> 8) & 0x00000000ff000000ULL) |
            ((x >> 24) & 0x0000000000ff0000ULL) |
            ((x >> 40) & 0x000000000000ff00ULL) |
            ((x >> 56) & 0x00000000000000ffULL);
    }

    template <typename T>
    inline constexpr uint64 readLE64(const T* ptr) noexcept {
        return readLE32(ptr) | uint64(readLE32(ptr + 4)) << 32;
    }

    inline constexpr void writeLE64(uint8* dst, uint64 v) noexcept {
        for (int i = 0; i < 8; ++i) dst[i] = uint8(v >> (i * 8));
    }

    inline constexpr uint32 PRIME32_1 = 0x9E3779B1U;
    inline constexpr uint32 PRIME32_2 = 0x85EBCA77U;
    inline constexpr uint32 PRIME32_3 = 0xC2B2AE3DU;

    inline constexpr uint64 PRIME64_1 = 0x9E3779B185EBCA87ULL;
    inline constexpr uint64 PRIME64_2 = 0xC2B2AE3D27D4EB4FULL;
    inline constexpr uint64 PRIME64_3 = 0x165667B19E3779F9ULL;
    inline constexpr uint64 PRIME64_4 = 0x85EBCA77C2B2AE63ULL;
    inline constexpr uint64 PRIME64_5 = 0x27D4EB2F165667C5ULL;

    inline constexpr size_t SECRET_DEFAULT_SIZE = 192;
    inline constexpr size_t SECRET_SIZE_MIN = 136;

    inline constexpr uint8 kSecret[SECRET_DEFAULT_SIZE]{
        0xb8, 0xfe, 0x6c, 0x39, 0x23, 0xa4, 0x4b, 0xbe, 0x7c, 0x01, 0x81, 0x2c,
        0xf7, 0x21, 0xad, 0x1c, 0xde, 0xd4, 0x6d, 0xe9, 0x83, 0x90, 0x97, 0xdb,
        0x72, 0x40, 0xa4, 0xa4, 0xb7, 0xb3, 0x67, 0x1f, 0xcb, 0x79, 0xe6, 0x4e,
        0xcc, 0xc0, 0xe5, 0x78, 0x82, 0x5a, 0xd0, 0x7d, 0xcc, 0xff, 0x72, 0x21,
        0xb8, 0x08, 0x46, 0x74, 0xf7, 0x43, 0x24, 0x8e, 0xe0, 0x35, 0x90, 0xe6,
        0x81, 0x3a, 0x26, 0x4c, 0x3c, 0x28, 0x52, 0xbb, 0x91, 0xc3, 0x00, 0xcb,
        0x88, 0xd0, 0x65, 0x8b, 0x1b, 0x53, 0x2e, 0xa3, 0x71, 0x64, 0x48, 0x97,
        0xa2, 0x0d, 0xf9, 0x4e, 0x38, 0x19, 0xef, 0x46, 0xa9, 0xde, 0xac, 0xd8,
        0xa8, 0xfa, 0x76, 0x3f, 0xe3, 0x9c, 0x34, 0x3f, 0xf9, 0xdc, 0xbb, 0xc7,
        0xc7, 0x0b, 0x4f, 0x1d, 0x8a, 0x51, 0xe0, 0x4b, 0xcd, 0xb4, 0x59, 0x31,
        0xc8, 0x9f, 0x7e, 0xc9, 0xd9, 0x78, 0x73, 0x64, 0xea, 0xc5, 0xac, 0x83,
        0x34, 0xd3, 0xeb, 0xc3, 0xc5, 0x81, 0xa0, 0xff, 0xfa, 0x13, 0x63, 0xeb,
        0x17, 0x0d, 0xdd, 0x51, 0xb7, 0xf0, 0xda, 0x49, 0xd3, 0x16, 0x55, 0x26,
        0x29, 0xd4, 0x68, 0x9e, 0x2b, 0x16, 0xbe, 0x58, 0x7d, 0x47, 0xa1, 0xfc,
        0x8f, 0xf8, 0xb8, 0xd1, 0x7a, 0xd0, 0x31, 0xce, 0x45, 0xcb, 0x3a, 0x8f,
        0x95, 0x16, 0x04, 0x28, 0xaf, 0xd7, 0xfb, 0xca, 0xbb, 0x4b, 0x40, 0x7e,
    };

    struct Uint64Pair {
        uint64 first;
        uint64 second;
    };

    inline constexpr Uint64Pair mult64to128(uint64 lhs, uint64 rhs) noexcept {
        uint64 lo_lo = uint64(uint32(lhs)) * uint32(rhs);
        uint64 hi_lo = (lhs >> 32) * uint32(rhs);
        uint64 lo_hi = uint32(lhs) * (rhs >> 32);
        uint64 hi_hi = (lhs >> 32) * (rhs >> 32);
        uint64 cross = (lo_lo >> 32) + uint32(hi_lo) + lo_hi;
        uint64 upper = (hi_lo >> 32) + (cross >> 32) + hi_hi;
        uint64 lower = (cross << 32) | uint32(lo_lo);
        return { lower, upper };
    }

    inline constexpr uint64 mul128_fold64(uint64 lhs, uint64 rhs) noexcept {
#if defined __GNUC__ && __WORDSIZE >= 64
        // It appears both GCC and Clang support evaluating __int128 as constexpr
        auto product = static_cast<unsigned __int128>(lhs) * rhs;
        return uint64(product >> 64) ^ uint64(product);
#else
        auto product = mult64to128(lhs, rhs);
        return product.first ^ product.second;
#endif
    }

    inline constexpr uint64 XXH64_avalanche(uint64 h) noexcept {
        h = (h ^ (h >> 33)) * PRIME64_2;
        h = (h ^ (h >> 29)) * PRIME64_3;
        return h ^ (h >> 32);
    }

    inline constexpr uint64 XXH3_avalanche(uint64 h) noexcept {
        h = (h ^ (h >> 37)) * 0x165667919E3779F9ULL;
        return h ^ (h >> 32);
    }

    inline constexpr uint64 rrmxmx(uint64 h, uint64 len) noexcept {
        h ^= ((h << 49) | (h >> 15)) ^ ((h << 24) | (h >> 40));
        h *= 0x9FB21C651E98DF25ULL;
        h ^= (h >> 35) + len;
        h *= 0x9FB21C651E98DF25ULL;
        return h ^ (h >> 28);
    }

    template <typename T, typename S>
    constexpr uint64 mix16B(const T* input, const S* secret,
        uint64 seed) noexcept {
        return mul128_fold64(readLE64(input) ^ (readLE64(secret) + seed),
            readLE64(input + 8) ^ (readLE64(secret + 8) - seed));
    }

    inline constexpr size_t STRIPE_LEN = 64;
    inline constexpr size_t SECRET_CONSUME_RATE = 8;
    inline constexpr size_t ACC_NB = STRIPE_LEN / sizeof(uint64);

    template <typename T, typename S>
    constexpr void accumulate_512(uint64* acc, const T* input,
        const S* secret) noexcept {
        for (size_t i = 0; i < ACC_NB; i++) {
            uint64 data_val = readLE64(input + 8 * i);
            uint64 data_key = data_val ^ readLE64(secret + i * 8);
            acc[i ^ 1] += data_val;
            acc[i] += uint32(data_key) * (data_key >> 32);
        }
    }

    template <typename T, typename S>
    constexpr uint64 hashLong_64b_internal(const T* input, size_t len,
        const S* secret,
        size_t secretSize) noexcept {
        uint64 acc[ACC_NB]{ PRIME32_3, PRIME64_1, PRIME64_2, PRIME64_3,
                             PRIME64_4, PRIME32_2, PRIME64_5, PRIME32_1 };
        size_t nbStripesPerBlock = (secretSize - STRIPE_LEN) / SECRET_CONSUME_RATE;
        size_t block_len = STRIPE_LEN * nbStripesPerBlock;
        size_t nb_blocks = (len - 1) / block_len;

        for (size_t n = 0; n < nb_blocks; n++) {
            for (size_t i = 0; i < nbStripesPerBlock; i++)
                accumulate_512(acc, input + n * block_len + i * STRIPE_LEN,
                    secret + i * SECRET_CONSUME_RATE);
            for (size_t i = 0; i < ACC_NB; i++)
                acc[i] = (acc[i] ^ (acc[i] >> 47) ^
                    readLE64(secret + secretSize - STRIPE_LEN + 8 * i)) *
                PRIME32_1;
        }

        size_t nbStripes = ((len - 1) - (block_len * nb_blocks)) / STRIPE_LEN;
        for (size_t i = 0; i < nbStripes; i++)
            accumulate_512(acc, input + nb_blocks * block_len + i * STRIPE_LEN,
                secret + i * SECRET_CONSUME_RATE);
        accumulate_512(acc, input + len - STRIPE_LEN,
            secret + secretSize - STRIPE_LEN - 7);
        uint64 result = len * PRIME64_1;
        for (size_t i = 0; i < 4; i++)
            result +=
            mul128_fold64(acc[2 * i] ^ readLE64(secret + 11 + 16 * i),
                acc[2 * i + 1] ^ readLE64(secret + 11 + 16 * i + 8));
        return XXH3_avalanche(result);
    }

    template <typename T, typename S, typename HashLong>
    constexpr uint64 XXH3_64bits_internal(const T* input, size_t len,
        uint64 seed, const S* secret,
        size_t secretLen,
        HashLong f_hashLong) noexcept {
        if (len == 0) {
            return XXH64_avalanche(seed ^
                (readLE64(secret + 56) ^ readLE64(secret + 64)));
        }
        else if (len < 4) {
            uint64 keyed = ((uint32(uint8(input[0])) << 16) |
                (uint32(uint8(input[len >> 1])) << 24) |
                uint8(input[len - 1]) | (uint32(len) << 8)) ^
                ((readLE32(secret) ^ readLE32(secret + 4)) + seed);
            return XXH64_avalanche(keyed);
        }
        else if (len <= 8) {
            uint64 keyed =
                (readLE32(input + len - 4) + (uint64(readLE32(input)) << 32)) ^
                ((readLE64(secret + 8) ^ readLE64(secret + 16)) -
                    (seed ^ (uint64(swap32(uint32(seed))) << 32)));
            return rrmxmx(keyed, len);
        }
        else if (len <= 16) {
            uint64 input_lo =
                readLE64(input) ^
                ((readLE64(secret + 24) ^ readLE64(secret + 32)) + seed);
            uint64 input_hi =
                readLE64(input + len - 8) ^
                ((readLE64(secret + 40) ^ readLE64(secret + 48)) - seed);
            uint64 acc =
                len + swap64(input_lo) + input_hi + mul128_fold64(input_lo, input_hi);
            return XXH3_avalanche(acc);
        }
        else if (len <= 128) {
            uint64 acc = len * PRIME64_1;
            size_t secret_off = 0;
            for (size_t i = 0, j = len; j > i; i += 16, j -= 16) {
                acc += mix16B(input + i, secret + secret_off, seed);
                acc += mix16B(input + j - 16, secret + secret_off + 16, seed);
                secret_off += 32;
            }
            return XXH3_avalanche(acc);
        }
        else if (len <= 240) {
            uint64 acc = len * PRIME64_1;
            for (size_t i = 0; i < 128; i += 16)
                acc += mix16B(input + i, secret + i, seed);
            acc = XXH3_avalanche(acc);
            for (size_t i = 128; i < len / 16 * 16; i += 16)
                acc += mix16B(input + i, secret + (i - 128) + 3, seed);
            acc += mix16B(input + len - 16, secret + SECRET_SIZE_MIN - 17, seed);
            return XXH3_avalanche(acc);
        }
        else {
            return f_hashLong(input, len, seed, secret, secretLen);
        }
    }

    template <typename T>
    constexpr uint64 XXH3_64bits_const(const T* input, size_t len) noexcept {
        return XXH3_64bits_internal(
            input, len, 0, kSecret, sizeof(kSecret),
            [](const T* input, size_t len, uint64, const void*,
                size_t) constexpr noexcept {
                    return hashLong_64b_internal(input, len, kSecret, sizeof(kSecret));
            });
    }
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
constexpr uint32 FHash32(const void* pData, size_t nBytes) noexcept
{
	return (uint32)FHashInternal::XXH3_64bits_const((const uint8*)pData, nBytes);
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
constexpr uint32 FHash32(const char* pStr) noexcept
{
    int Length = 0;
    while (pStr[Length])
        Length++;
    return (uint32)FHashInternal::XXH3_64bits_const(pStr, Length);
}

// ----------------------------------------------------------------
// Function:	FHash32
// Description: N/A
// ----------------------------------------------------------------
constexpr uint32 FHash32(const FString& Str) noexcept
{
	return (uint32)FHashInternal::XXH3_64bits_const(Str.GetPtr(), Str.GetLength());
}

// ----------------------------------------------------------------
// Function:	FHash64
// Description: N/A
// ----------------------------------------------------------------
constexpr uint64 FHash64(const void* pData, size_t nBytes) noexcept
{
	return FHashInternal::XXH3_64bits_const((const uint8*)pData, nBytes);
}

// ----------------------------------------------------------------
// Function:	FHash64
// Description: N/A
// ----------------------------------------------------------------
constexpr uint64 FHash64(const char* pStr) noexcept
{
    int Length = 0;
	while (pStr[Length])
		Length++;
    return FHashInternal::XXH3_64bits_const(pStr, Length);
}

// ----------------------------------------------------------------
// Function:	FHash64
// Description: N/A
// ----------------------------------------------------------------
constexpr uint64 FHash64(const FString& Str) noexcept
{
	return FHashInternal::XXH3_64bits_const(Str.GetPtr(), Str.GetLength());
}

// ----------------------------------------------------------------
// Function:	FHash64
// Description: N/A
// ----------------------------------------------------------------
constexpr uint64 FHash64(const FStaticString& Str) noexcept
{
	return FHashInternal::XXH3_64bits_const(Str.GetPtr(), Str.GetLength());
}

// Predefined hashes
inline constexpr auto F_HASH32_EMPTYSTRING = FHash32("");
inline constexpr auto F_HASH64_EMPTYSTRING = FHash64("");

// Defines
#define F_HASH32(Expression) FHash32(#Expression)
#define F_HASH64(Expression) FHash64(#Expression)
#define F_DECLARE_UNIQUE_CONSTANT(Name) constexpr uint32 F_UNUSED Name = FHash32(#Name)