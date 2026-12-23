# Vice FFT

[![MITNC-1.0 license](https://img.shields.io/badge/License-MITNC--1.0-2563eb)](LICENSE.md)

[한국어](README.ko.md)

Vice FFT is Vice Audio's single-precision real FFT. It is a header-only C++20 library with no external dependencies. It uses SSE2 on x86-64 and provides a scalar path for targets without SSE2.

Include `<viceaudio/fft/real_fft.hpp>` to use the library. When adding it to a CMake project with `add_subdirectory`, link against `ViceAudio::FFT`.

`viceaudio::fft::RealFft(order)` prepares a transform of size `N = 2^order`. Orders 6 through 16 are supported. Other values throw `std::invalid_argument`.

| Method | Inputs and outputs |
| --- | --- |
| `forward` | Takes N time-domain samples and writes N/2+1 real and imaginary values each, covering bins 0 through N/2. |
| `backward` | Takes N/2+1 real and imaginary values each and writes N time-domain samples. Multiply the round-trip result by `2/N` to recover the original scale. |
| `forwardPower` | Takes N time-domain samples and writes N/2+1 unnormalized squared magnitudes. |

Use separate, non-overlapping input and output buffers. The constructor allocates scratch memory, which transform calls reuse. Use an instance for only one transform call at a time.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Provenance and license

On 2026-11-28, Vice Audio extracted the two FFT headers from Lamp commit `5817f343515a06bdf5e38ec1b7b99ec62a0e2d73` and changed their namespace from `lamp::dsp` to `viceaudio::fft` for standalone use. This revision is licensed under [MITNC-1.0](LICENSE.md). The earlier `v0.1.0-rc.1` release remains under AGPL-3.0-only.


[Source notice / 변경 고지](NOTICE.md)
