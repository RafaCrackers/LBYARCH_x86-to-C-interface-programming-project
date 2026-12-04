#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define RUNS 30

// Function from the assembly file
extern void imgCvtGrayInttoFloat(uint8_t input[], float output[], size_t count);

// Get the current time in seconds
double getTime(void)
{
#ifdef _WIN32
    LARGE_INTEGER time, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&time);
    return (double)time.QuadPart / frequency.QuadPart;
#else
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    return time.tv_sec + time.tv_nsec / 1000000000.0;
#endif
}

// Compare the assembly output with the expected C result
size_t checkCorrectness(uint8_t input[], float output[], size_t count)
{
    size_t passed = 0;

    for (size_t i = 0; i < count; i++)
    {
        float expected = input[i] / 255.0f;
        float error = fabsf(output[i] - expected);

        if (error <= 0.000001f && output[i] >= 0.0f && output[i] <= 1.0f)
            passed++;
    }

    return passed;
}

// Read an image, convert it, then display the result
int runImage(void)
{
    int height, width;
    int pixel;

    printf("Enter height and width: ");
    if (scanf("%9d %9d", &height, &width) != 2 || height <= 0 || width <= 0)
    {
        printf("Invalid image size.\n");
        return 1;
    }

    size_t count = (size_t)height * width;
    if (count > SIZE_MAX / sizeof(float))
    {
        printf("Image is too large.\n");
        return 1;
    }

    // Allocate memory for the two images
    uint8_t *input = malloc(count * sizeof(uint8_t));
    float *output = malloc(count * sizeof(float));

    if (input == NULL || output == NULL)
    {
        printf("Memory allocation failed.\n");
        free(input);
        free(output);
        return 1;
    }

    printf("Enter %zu integer pixels (0-255):\n", count);
    for (size_t i = 0; i < count; i++)
    {
        // Allow commas, spaces and line breaks before each pixel
        int ch = getchar();
        while (ch == ',' || ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t')
            ch = getchar();
        if (ch != EOF)
            ungetc(ch, stdin);

        if (scanf("%9d", &pixel) != 1 || pixel < 0 || pixel > 255)
        {
            printf("Invalid pixel value.\n");
            free(input);
            free(output);
            return 1;
        }
        // Reject a partially read number or invalid character
        ch = getchar();
        if (ch != EOF && ch != ',' && ch != ' ' && ch != '\n' && ch != '\r' && ch != '\t')
        {
            printf("Invalid pixel value.\n");
            free(input);
            free(output);
            return 1;
        }
        input[i] = (uint8_t)pixel;
    }

    // Call the assembly function to convert the image
    imgCvtGrayInttoFloat(input, output, count);

    printf("\nConverted grayscale image:\n");
    for (int row = 0; row < height; row++)
    {
        for (int col = 0; col < width; col++)
            printf("%.2f ", output[(size_t)row * width + col]);
        printf("\n");
    }

    size_t passed = checkCorrectness(input, output, count);
    printf("Correctness check: %s (%zu/%zu pixels passed)\n",
           passed == count ? "PASS" : "FAIL", passed, count);

    free(input);
    free(output);
    return passed == count ? 0 : 1;
}

// Test every possible uint8_t value, including 0 and 255
int runSelfTest(void)
{
    uint8_t input[256];
    float output[256];

    for (int i = 0; i < 256; i++)
        input[i] = (uint8_t)i;

    imgCvtGrayInttoFloat(input, output, 256);
    size_t passed = checkCorrectness(input, output, 256);
    printf("Correctness check: %s (%zu/256 pixels passed)\n",
           passed == 256 ? "PASS" : "FAIL", passed);
    printf("Boundary values: 0 -> %.2f, 255 -> %.2f\n", output[0], output[255]);

    float test = 123.0f;
    imgCvtGrayInttoFloat(NULL, &test, 0);
    printf("Zero-pixel test: %s\n", test == 123.0f ? "PASS" : "FAIL");
    return passed == 256 && test == 123.0f ? 0 : 1;
}

// Run the assembly function 30 times for one image size
int benchmark(int height, int width)
{
    size_t count = (size_t)height * width;
    uint8_t *input = malloc(count * sizeof(uint8_t));
    float *output = malloc(count * sizeof(float));
    double totalTime = 0.0;
    size_t totalPassed = 0;

    if (input == NULL || output == NULL)
    {
        printf("Memory allocation failed.\n");
        free(input);
        free(output);
        return 1;
    }

    // Generate random pixels before timing
    for (size_t i = 0; i < count; i++)
        input[i] = rand() % 256;

    // One untimed warm-up to initialize the output memory
    imgCvtGrayInttoFloat(input, output, count);

    for (int run = 0; run < RUNS; run++)
    {
        double start = getTime();
        imgCvtGrayInttoFloat(input, output, count);
        double end = getTime();

        totalTime += end - start;

        // Check results AFTER timing the assembly function
        totalPassed += checkCorrectness(input, output, count);
    }

    double average = totalTime / RUNS * 1000000.0;
    printf("\nImage size: %d x %d (%zu pixels)\n", height, width, count);
    printf("Runs: %d\n", RUNS);
    printf("Average execution time: %.3f microseconds\n", average);
    printf("Correctness check: %s (%zu/%zu pixel results passed)\n",
           totalPassed == count * RUNS ? "PASS" : "FAIL", totalPassed, count * RUNS);

    free(input);
    free(output);
    return totalPassed == count * RUNS ? 0 : 1;
}

int main(int argc, char *argv[])
{
    if (argc == 1)
        return runImage();

    if (argc == 2 && strcmp(argv[1], "--self-test") == 0)
        return runSelfTest();

    if (argc == 2 && strcmp(argv[1], "--benchmark") == 0)
    {
        srand(12345);
        printf("Assembly-only benchmark\n");
        int result1 = benchmark(10, 10);
        int result2 = benchmark(100, 100);
        int result3 = benchmark(1000, 1000);
        return result1 || result2 || result3;
    }

    printf("Usage: grayscale [--self-test | --benchmark]\n");
    return 1;
}
