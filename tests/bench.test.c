#include <errno.h>
#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "base64.h"

#define ITERATIONS 50

// Prevent compiler from optimizing away the function calls under -O3
static volatile size_t sink = 0;

static double get_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void benchmark_size(const char *label, size_t size_bytes, bool url_safe) {
    // Allocate raw input buffer
    uint8_t *raw_input = malloc(size_bytes);
    if (!raw_input) {
        perror("malloc raw_input");
        exit(EXIT_FAILURE);
    }

    // Fill with deterministic pseudo-random bytes
    for (size_t i = 0; i < size_bytes; i++) {
        raw_input[i] = (uint8_t)((i * 31 + 17) & 0xFF);
    }

    // Allocate encoded and decoded buffers using your header helpers
    size_t max_enc_len = base64_encode_len(size_bytes);
    char *encoded = malloc(max_enc_len);
    if (!encoded) {
        perror("malloc encoded");
        exit(EXIT_FAILURE);
    }

    // Perform one encode to get exact encoded length for the decode benchmark
    size_t actual_enc_len = base64_encode(raw_input, size_bytes, encoded, url_safe);

    size_t max_dec_len = base64_decode_len(actual_enc_len);
    uint8_t *decoded = malloc(max_dec_len);
    if (!decoded) {
        perror("malloc decoded");
        exit(EXIT_FAILURE);
    }

    // Sanity check: verify round-trip accuracy before timing
    size_t actual_dec_len = base64_decode(encoded, actual_enc_len, decoded);
    if (actual_dec_len != size_bytes || memcmp(raw_input, decoded, size_bytes) != 0) {
        fprintf(stderr, "Error: Round-trip verification failed for %s!\n", label);
        exit(EXIT_FAILURE);
    }

    // --- 1. Benchmark Encoding ---
    double enc_min = 1e9;
    double enc_total = 0.0;

    for (int i = 0; i < ITERATIONS; i++) {
        double start = get_time_sec();
        sink = base64_encode(raw_input, size_bytes, encoded, url_safe);
        double elapsed = get_time_sec() - start;

        enc_total += elapsed;
        if (elapsed < enc_min) enc_min = elapsed;
    }

    // --- 2. Benchmark Decoding ---
    double dec_min = 1e9;
    double dec_total = 0.0;

    for (int i = 0; i < ITERATIONS; i++) {
        double start = get_time_sec();
        sink = base64_decode(encoded, actual_enc_len, decoded);
        double elapsed = get_time_sec() - start;

        dec_total += elapsed;
        if (elapsed < dec_min) dec_min = elapsed;
    }

    double mb = (double)size_bytes / (1024.0 * 1024.0);
    double enc_peak_mbps = mb / enc_min;
    double dec_peak_mbps = mb / dec_min;

    printf("%-14s | Encode: %8.2f MB/s (min %6.3f ms) | Decode: %8.2f MB/s (min %6.3f ms)\n",
           label,
           enc_peak_mbps, (enc_min * 1000.0),
           dec_peak_mbps, (dec_min * 1000.0));

    free(raw_input);
    free(encoded);
    free(decoded);
}

int main(void) {
    printf("Benchmarking base64.h (%d iterations per size)...\n", ITERATIONS);
    printf("-------------------------------------------------------------------------------------\n");

    // 1. L1 Cache size (~4 KB)
    benchmark_size("4 KB (L1)", 4 * 1024, false);

    // 2. L2 Cache size (~256 KB)
    benchmark_size("256 KB (L2)", 256 * 1024, false);

    // 3. L3 Cache size (~4 MB)
    benchmark_size("4 MB (L3)", 4 * 1024 * 1024, false);

    // 4. Main RAM / Memory bandwidth bound (~64 MB)
    benchmark_size("64 MB (RAM)", 64 * 1024 * 1024, false);

    printf("-------------------------------------------------------------------------------------\n");
    return 0;
}