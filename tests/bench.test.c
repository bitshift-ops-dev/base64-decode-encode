#include <pthread.h>
#include <stddef.h>
#include "base64.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const size_t input_size = 10 * 1024 * 1024; // 10 MB
const size_t output_size = ((input_size + 2) / 3) * 4 + 1;
const int iterations = 100; // 10 MB * 100 = 1 GB

int main(void) {
    // Attempt to force MacOS to use the Performance Core.
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);

    // Allocate standard buffers
    uint8_t *src = malloc(input_size);
    char *dst    = malloc(output_size);
    if (!src || !dst) return 1;

    // Fill input with sample bytes
    memset(src, 0xAB, input_size);

    // Loads stuff into CPU cache
    volatile size_t sink = base64_encode(src, input_size, dst, false);

    // Start timer
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < iterations; i++) {
        sink += base64_encode(src, input_size, dst, false);
    }

    // Stop timer
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Prevent 'sink' from being optimized away by -O3
    if (sink == 0) printf("ignore\n");

    // Calculate elapsed time and speed
    double nano_to_sec = (end.tv_nsec - start.tv_nsec) / 1e9;
    double elapsed = (end.tv_sec - start.tv_sec) + nano_to_sec;
    double total_mb = (double)(input_size * iterations) / (1024.0 * 1024.0);
    double mb_per_sec = total_mb / elapsed;

    printf("Encoded %.0f MB in %.3f seconds\n", total_mb, elapsed);
    printf("Throughput: %.2f MB/s (%.2f GB/s)\n", mb_per_sec, mb_per_sec / 1024.0);

    free(src);
    free(dst);
    return 0;
}