// SPDX-License-Identifier: LicenseRef-MITNC-1.0
// Copyright (C) 2026 ViceAudio
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "real_fft_lanes.hpp"

namespace viceaudio::fft {

    // One prepared owner, called serially. Pack adjacent real samples into a
    // half-length complex transform, then recover the even and odd spectra.
    class RealFft final {
        static std::size_t checkedHalfSize(std::size_t order) {
            if (order < 6 || order > 16)
                throw std::invalid_argument("Unsupported real FFT order");
            return std::size_t{1} << (order - 1);
        }

        const std::size_t half_;
        std::vector<std::uint16_t> reversed_;
        std::vector<float> real_, imag_, stageCos_, stageSin_, splitReal_, splitImag_;
        std::vector<float> inverseRe_, inverseIm_;

        using Lanes = detail::FftLanes;
        struct ComplexLanes {
            Lanes re, im;
        };
        static ComplexLanes sum(ComplexLanes a, ComplexLanes b) noexcept { return {a.re + b.re, a.im + b.im}; }
        static ComplexLanes diff(ComplexLanes a, ComplexLanes b) noexcept { return {a.re - b.re, a.im - b.im}; }
        ComplexLanes load(std::size_t i) const noexcept {
            return {Lanes::load(real_.data() + i), Lanes::load(imag_.data() + i)};
        }
        void store(std::size_t i, ComplexLanes x) noexcept {
            x.re.store(real_.data() + i);
            x.im.store(imag_.data() + i);
        }
        ComplexLanes rotate(ComplexLanes x, std::size_t root) const noexcept {
            const auto c = Lanes::load(stageCos_.data() + root), s = Lanes::load(stageSin_.data() + root);
            return {c * x.re - s * x.im, c * x.im + s * x.re};
        }

        void butterflies() noexcept {
            std::size_t width = 4;
            for (; 4 * width <= half_; width *= 4) {
                for (std::size_t base = 0; base < half_; base += 4 * width) {
                    for (std::size_t j = 0; j < width; j += 4) {
                        const auto i = base + j;
                        const auto a = load(i);
                        const auto two = rotate(load(i + width), width + j);
                        const auto one = rotate(load(i + 2 * width), 2 * width + j);
                        const auto three = rotate(load(i + 3 * width), 3 * width + j);
                        const auto even = sum(a, two), odd = sum(one, three);
                        const auto evenDiff = diff(a, two), oddDiff = diff(one, three);
                        store(i, sum(even, odd));
                        store(i + 2 * width, diff(even, odd));
                        store(i + width, {evenDiff.re + oddDiff.im, evenDiff.im - oddDiff.re});
                        store(i + 3 * width, {evenDiff.re - oddDiff.im, evenDiff.im + oddDiff.re});
                    }
                }
            }
            if (width < half_) {
                for (std::size_t j = 0; j < width; j += 4) {
                    const auto a = load(j), b = rotate(load(j + width), width + j);
                    store(j, sum(a, b));
                    store(j + width, diff(a, b));
                }
            }
        }

        // Fold the bit-reversal and first two radix stages into one pass. Four
        // consecutive complex pairs form lanes for four independent butterflies.
        template <bool Interleaved>
        void prepare(const float* re, const float* im) noexcept {
            const auto quarter = half_ / 4;
            auto input = [&](std::size_t k) -> ComplexLanes {
                if constexpr (Interleaved) {
                    const auto a = Lanes::load(re + 2 * k);
                    const auto b = Lanes::load(re + 2 * k + 4);
                    return {Lanes::even(a, b), Lanes::odd(a, b)};
                } else {
                    return {Lanes::load(re + k), Lanes::load(im + k)};
                }
            };
            auto process = [&](std::size_t k) {
                const auto a = input(k), b = input(k + 2 * quarter), c = input(k + quarter), d = input(k + 3 * quarter);
                const auto x = sum(a, b), y = diff(a, b), z = sum(c, d), w = diff(c, d);
                auto v0 = sum(x, z), v2 = diff(x, z);
                ComplexLanes v1{y.re + w.im, y.im - w.re};
                ComplexLanes v3{y.re - w.im, y.im + w.re};
                Lanes::transpose(v0.re, v1.re, v2.re, v3.re);
                Lanes::transpose(v0.im, v1.im, v2.im, v3.im);
                const auto target = reversed_[k / 4];
                store(target, v0);
                store(target + half_ / 2, v1);
                store(target + half_ / 4, v2);
                store(target + 3 * half_ / 4, v3);
            };
            // Complete adjacent 16-byte writes together once the work buffers exceed L1.
            if (half_ >= 8192) {
                const auto stride = quarter / 4;
                for (std::size_t k = 0; k < stride; k += 4) {
                    process(k);
                    process(k + 2 * stride);
                    process(k + stride);
                    process(k + 3 * stride);
                }
            } else {
                for (std::size_t k = 0; k < quarter; k += 4)
                    process(k);
            }
        }

        // For A=Z[k], B=conj(Z[M-k]), the corresponding real bins are
        // E+T and conj(E-T), where E=(A+B)/2 and T=-i*W*(A-B)/2.
        // The inverse conjugates the rotation and the result so that the same
        // negative-exponent complex transform yields the unscaled N/2 inverse.
        template <bool Inverse, bool Power = false>
        void split(const float* re, const float* im, float* outRe, float* outIm) const noexcept {
            const auto middle = half_ / 2;
            auto write = [&](std::size_t k, float r, float i) {
                if constexpr (Power)
                    outRe[k] = r * r + i * i;
                else {
                    outRe[k] = r;
                    outIm[k] = i;
                }
            };
            auto write4 = [&](std::size_t k, ComplexLanes x) {
                if constexpr (Power)
                    (x.re * x.re + x.im * x.im).store(outRe + k);
                else {
                    x.re.store(outRe + k);
                    x.im.store(outIm + k);
                }
            };
            const auto scale = Lanes::half();
            std::size_t k = 1;
            for (; k + 3 < middle; k += 4) {
                const auto back = half_ - k - 3;
                const auto ar = Lanes::load(re + k), ai = Lanes::load(im + k);
                const auto br = Lanes::load(re + back).reverse(), bi = Lanes::load(im + back).reverse();
                const auto er = scale * (ar + br), ei = scale * (ai - bi);
                const auto dr = scale * (ar - br), di = scale * (ai + bi);
                const auto c = Lanes::load(splitReal_.data() + k);
                auto sn = Lanes::load(splitImag_.data() + k);
                if constexpr (Inverse)
                    sn = -sn;
                const auto tr = c * dr - sn * di, ti = c * di + sn * dr;
                auto aiOut = ei + ti, biOut = ti - ei;
                if constexpr (Inverse) {
                    aiOut = -aiOut;
                    biOut = -biOut;
                }
                write4(k, {er + tr, aiOut});
                write4(back, {(er - tr).reverse(), biOut.reverse()});
            }
            for (; k < middle; ++k) {
                const auto mirror = half_ - k;
                const float dr = .5f * (re[k] - re[mirror]), di = .5f * (im[k] + im[mirror]);
                const float er = .5f * (re[k] + re[mirror]), ei = .5f * (im[k] - im[mirror]);
                const float sn = Inverse ? -splitImag_[k] : splitImag_[k];
                const float tr = splitReal_[k] * dr - sn * di, ti = splitReal_[k] * di + sn * dr;
                write(k, er + tr, Inverse ? -(ei + ti) : ei + ti);
                write(mirror, er - tr, Inverse ? ei - ti : ti - ei);
            }
            write(middle, re[middle], Inverse ? im[middle] : -im[middle]);
            if constexpr (!Inverse) {
                write(0, re[0] + im[0], 0.f);
                write(half_, re[0] - im[0], 0.f);
            } else {
                write(0, .5f * (re[0] + re[half_]), -.5f * (re[0] - re[half_]));
            }
        }

    public:
        explicit RealFft(std::size_t order) :
            half_(checkedHalfSize(order)), reversed_(half_ / 16), real_(half_), imag_(half_), stageCos_(half_),
            stageSin_(half_), splitReal_(half_ / 2), splitImag_(half_ / 2), inverseRe_(half_), inverseIm_(half_) {
            // Store only the bit-reversed destination of each four-pair input group.
            for (std::size_t i = 1; i < reversed_.size(); ++i)
                reversed_[i] = static_cast<std::uint16_t>((reversed_[i / 2] >> 1) | ((i & 1) * (half_ / 8)));
            std::size_t width = 4;
            auto root = [&](std::size_t i, double angle) {
                stageCos_[i] = float(std::cos(angle));
                stageSin_[i] = float(std::sin(angle));
            };
            for (; 4 * width <= half_; width *= 4) {
                for (std::size_t j = 0; j < width; ++j) {
                    const auto angle = -std::numbers::pi * double(j) / (2. * double(width));
                    root(width + j, 2. * angle);
                    root(2 * width + j, angle);
                    root(3 * width + j, 3. * angle);
                }
            }
            if (width < half_) {
                for (std::size_t j = 0; j < width; ++j)
                    root(width + j, -std::numbers::pi * double(j) / double(width));
            }
            for (std::size_t k = 0; k < half_ / 2; ++k) {
                const auto angle = std::numbers::pi * double(k) / double(half_);
                splitReal_[k] = float(-std::sin(angle));
                splitImag_[k] = float(-std::cos(angle));
            }
        }

        RealFft(const RealFft&) = delete;
        RealFft& operator=(const RealFft&) = delete;

        [[nodiscard]] std::size_t size() const noexcept { return 2 * half_; }

        void forward(const float* input, std::array<float*, 2> output) noexcept {
            prepare<true>(input, nullptr);
            butterflies();
            split<false>(real_.data(), imag_.data(), output[0], output[1]);
        }

        void backward(std::array<const float*, 2> input, float* output) noexcept {
            split<true>(input[0], input[1], inverseRe_.data(), inverseIm_.data());
            prepare<false>(inverseRe_.data(), inverseIm_.data());
            butterflies();
            for (std::size_t j = 0; j < half_; ++j) {
                output[2 * j] = real_[j];
                output[2 * j + 1] = -imag_[j];
            }
        }

        void forwardPower(const float* input, float* output) noexcept {
            prepare<true>(input, nullptr);
            butterflies();
            split<false, true>(real_.data(), imag_.data(), output, nullptr);
        }
    };
} // namespace viceaudio::fft
