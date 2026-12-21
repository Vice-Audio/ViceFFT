// SPDX-License-Identifier: LicenseRef-MITNC-1.0
// Copyright (C) 2026 ViceAudio
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace viceaudio::fft::detail {

    // The four columns of a radix-4 butterfly. Each operation also has a
    // scalar definition for targets without SSE2.
    struct FftLanes {
#if defined(__SSE2__) || defined(_M_X64)
        __m128 value;
        static FftLanes load(const float* p) noexcept { return {_mm_loadu_ps(p)}; }
        void store(float* p) const noexcept { _mm_storeu_ps(p, value); }
        static FftLanes half() noexcept { return {_mm_set1_ps(.5f)}; }
        friend FftLanes operator+(FftLanes a, FftLanes b) noexcept { return {_mm_add_ps(a.value, b.value)}; }
        friend FftLanes operator-(FftLanes a, FftLanes b) noexcept { return {_mm_sub_ps(a.value, b.value)}; }
        friend FftLanes operator*(FftLanes a, FftLanes b) noexcept { return {_mm_mul_ps(a.value, b.value)}; }
        FftLanes operator-() const noexcept { return {_mm_xor_ps(value, _mm_set1_ps(-0.f))}; }
        FftLanes reverse() const noexcept { return {_mm_shuffle_ps(value, value, _MM_SHUFFLE(0, 1, 2, 3))}; }
        static FftLanes even(FftLanes a, FftLanes b) noexcept {
            return {_mm_shuffle_ps(a.value, b.value, _MM_SHUFFLE(2, 0, 2, 0))};
        }
        static FftLanes odd(FftLanes a, FftLanes b) noexcept {
            return {_mm_shuffle_ps(a.value, b.value, _MM_SHUFFLE(3, 1, 3, 1))};
        }
        static void transpose(FftLanes& a, FftLanes& b, FftLanes& c, FftLanes& d) noexcept {
            _MM_TRANSPOSE4_PS(a.value, b.value, c.value, d.value);
        }
#else
        std::array<float, 4> value;
        static FftLanes load(const float* p) noexcept { return {{p[0], p[1], p[2], p[3]}}; }
        void store(float* p) const noexcept { std::copy(value.begin(), value.end(), p); }
        static FftLanes half() noexcept { return {{.5f, .5f, .5f, .5f}}; }
        friend FftLanes operator+(FftLanes a, FftLanes b) noexcept {
            for (std::size_t i = 0; i < 4; ++i)
                a.value[i] += b.value[i];
            return a;
        }
        friend FftLanes operator-(FftLanes a, FftLanes b) noexcept {
            for (std::size_t i = 0; i < 4; ++i)
                a.value[i] -= b.value[i];
            return a;
        }
        friend FftLanes operator*(FftLanes a, FftLanes b) noexcept {
            for (std::size_t i = 0; i < 4; ++i)
                a.value[i] *= b.value[i];
            return a;
        }
        FftLanes operator-() const noexcept { return {{-value[0], -value[1], -value[2], -value[3]}}; }
        FftLanes reverse() const noexcept { return {{value[3], value[2], value[1], value[0]}}; }
        static FftLanes even(FftLanes a, FftLanes b) noexcept {
            return {{a.value[0], a.value[2], b.value[0], b.value[2]}};
        }
        static FftLanes odd(FftLanes a, FftLanes b) noexcept {
            return {{a.value[1], a.value[3], b.value[1], b.value[3]}};
        }
        static void transpose(FftLanes& a, FftLanes& b, FftLanes& c, FftLanes& d) noexcept {
            const FftLanes rows[]{a, b, c, d};
            for (std::size_t i = 0; i < 4; ++i) {
                a.value[i] = rows[i].value[0];
                b.value[i] = rows[i].value[1];
                c.value[i] = rows[i].value[2];
                d.value[i] = rows[i].value[3];
            }
        }
#endif
    };
} // namespace viceaudio::fft::detail
