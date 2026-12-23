# Vice FFT

[![MITNC-1.0 라이선스](https://img.shields.io/badge/License-MITNC--1.0-2563eb)](LICENSE.md)

[English](README.md)

Vice Audio의 단정밀도 실수 FFT입니다. C++20 헤더만으로 구성되며 외부 라이브러리 의존성이 없습니다. x86-64에서 SSE2 경로를 쓰고, SSE2를 사용할 수 없는 대상에는 스칼라 경로가 있습니다.

`<viceaudio/fft/real_fft.hpp>` 헤더를 포함해 사용합니다. CMake 프로젝트에 `add_subdirectory`로 추가했다면 `ViceAudio::FFT`에 링크하세요.

`viceaudio::fft::RealFft(order)`는 `N = 2^order` 크기의 변환을 준비합니다. 지원 범위는 order 6~16이며 그 밖의 값에는 `std::invalid_argument` 예외가 발생합니다.

| 메서드 | 입력과 출력 |
| --- | --- |
| `forward` | 시간 영역 샘플 N개를 받아 0~N/2 빈의 실수부와 허수부 각 N/2+1개를 출력합니다. |
| `backward` | 실수부와 허수부 각 N/2+1개를 받아 시간 영역 샘플 N개를 출력합니다. 순·역변환 결과에 `2/N`을 곱하면 원래 스케일로 돌아옵니다. |
| `forwardPower` | 시간 영역 샘플 N개를 받아 정규화하지 않은 제곱 크기 N/2+1개를 출력합니다. |

입출력 버퍼는 겹치지 않게 준비하세요. 작업 메모리는 객체를 생성할 때 할당합니다. 변환에서 작업 버퍼를 재사용하므로 한 객체에서는 한 번에 한 변환만 호출하세요.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## 출처 및 라이선스

FFT 구현은 Vice Audio Lamp의 `5817f343515a06bdf5e38ec1b7b99ec62a0e2d73` 커밋에서 가져왔으며 독립 사용을 위해 네임스페이스를 분리했습니다. 이 리비전에는 [MITNC-1.0](LICENSE.md)을 적용합니다. 기존 `v0.1.0-rc.1` 배포본은 AGPL-3.0-only를 유지합니다.
