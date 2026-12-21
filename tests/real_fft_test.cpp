// SPDX-License-Identifier: LicenseRef-MITNC-1.0
// Copyright (C) 2026 Vice Audio

#include <viceaudio/fft/real_fft.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
constexpr float guard = -12345.f;
constexpr double tolerance = 3e-6;

void check(bool passed, const char* condition, std::size_t order) {
    if (!passed) {
        std::cerr << "order " << order << ": " << condition << '\n';
        throw std::runtime_error(condition);
    }
}

std::complex<double> directBin(const std::vector<float>& input, std::size_t bin) {
    const auto step = -2. * std::numbers::pi * double(bin) / double(input.size());
    std::complex<double> sum{};
    for (std::size_t i = 0; i < input.size(); ++i)
        sum += double(input[i]) * std::polar(1., step * double(i));
    return sum;
}
} // namespace

int main() {
    try {
        for (const auto order : {5u, 17u}) {
            try {
                const viceaudio::fft::RealFft invalid(order);
                check(false, "unsupported order accepted", order);
            } catch (const std::invalid_argument&) {
            }
        }
        for (std::size_t order = 6; order <= 16; ++order) {
            viceaudio::fft::RealFft fft(order);
            const auto n = std::size_t{1} << order;
            check(fft.size() == n, "size", order);
            const auto bins = n / 2 + 1;
            std::vector<float> input(n), output(n + 1, guard),
                real(bins + 1, guard), imag(bins + 1, guard), power(bins + 1, guard);
            for (std::size_t i = 0; i < n; ++i) {
                const auto angle = 2. * std::numbers::pi * 7. * double(i) / double(n);
                input[i] = float(.125 + .25 * std::sin(angle) + (i % 2 ? -.125 : .125));
            }
            input[1] += .5f;
            const auto before = input;
            fft.forward(input.data(), {real.data(), imag.data()});
            fft.forwardPower(input.data(), power.data());
            fft.backward({real.data(), imag.data()}, output.data());
            check(input == before, "input modified", order);
            check(imag[0] == 0.f && imag[n / 2] == 0.f, "imaginary endpoints", order);
            check(output.back() == guard && real.back() == guard &&
                  imag.back() == guard && power.back() == guard, "output guard overwritten", order);
            for (const auto k : std::array<std::size_t, 5>{0, 1, 7, n / 2 - 1, n / 2}) {
                const auto error = std::complex<double>{real[k], imag[k]} - directBin(input, k);
                check(std::abs(error) / double(n) <= tolerance, "direct DFT comparison", order);
            }
            for (std::size_t k = 0; k < bins; ++k) {
                const auto expected = std::norm(std::complex<double>{real[k], imag[k]});
                check(std::abs(power[k] - expected) / double(n) / double(n) <= tolerance,
                      "power spectrum", order);
            }
            for (std::size_t i = 0; i < n; ++i)
                check(std::abs(output[i] * (2. / double(n)) - input[i]) <= tolerance,
                      "round trip", order);
        }
    } catch (const std::exception&) {
        return 1;
    }
    std::cout << "Vice FFT: orders 6-16, direct DFT, power, inverse and buffer guards passed\n";
}
