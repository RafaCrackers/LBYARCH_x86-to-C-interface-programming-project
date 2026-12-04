# Grayscale Image Conversion (C and x86-64 Assembly)

Converts unsigned 8-bit grayscale pixels (0–255) to single-precision floating-point pixels (0.0–1.0) using `f = i / 255.0`. C handles input, memory allocation, output, timing and correctness checks. The assembly function `imgCvtGrayInttoFloat()` performs the conversion using XMM0, XMM1, MOVSS, CVTSI2SS and DIVSS.

## Compilation and execution (Windows)

Requirements: NASM and 64-bit GCC (MinGW-w64). Open Command Prompt in the project folder.

```cmd
nasm -f win64 imgCvtGrayInttoFloat.asm -o imgCvtGrayInttoFloat.obj
gcc -std=c11 -O2 main.c imgCvtGrayInttoFloat.obj -o grayscale.exe
grayscale.exe
```

Sample input:

```text
3 4
64, 89, 114, 84
140, 166, 191, 84
216, 242, 38, 84
```

## Correctness check

C computes the expected value independently using `input[i] / 255.0f`. A result passes if the absolute error is at most 0.000001 and the value is within 0.0–1.0. The sample should pass all 12 pixels. Run `grayscale.exe --self-test` to check all 256 possible input values and the zero-pixel case.

<!-- Replace this comment with the image line below after saving your actual Windows screenshot. -->
<!-- ![Program output and correctness check](screenshots/sample-output.png) -->

## Execution time and performance analysis

Run:

```cmd
grayscale.exe --benchmark
```

The program generates random pixels and measures 30 assembly function calls for each image size using QueryPerformanceCounter on Windows. Memory allocation, random input generation, printing, correctness checks and the warm-up call are excluded from timing. The reported average is in microseconds.

| Image size | Timed runs | Average execution time (µs) | Correctness |
|---|---:|---:|---|
| 10 × 10 | 30 | 0.650 microseconds | PASS |
| 100 × 100 | 30 | 48.790 microseconds | PASS |
| 1000 × 1000 | 30 | 4106.567 microseconds | PASS |

The conversion processes one pixel per iteration, giving it a time complexity of O(height × width). Larger images are expected to take longer; cache effects and timer overhead can influence the measurements. [Replace this sentence with a brief comparison of your actual measured times.]

## Demo video

[Video Demo](https://youtu.be/RJHtamWAdno)

## Members

- Ramon Florito A. Rodriguez