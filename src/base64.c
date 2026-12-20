#include "base64.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

// Static globals
#define CHUNK_SIZE 3
#define DECODE_CHUNK_SIZE (CHUNK_SIZE + 1)
static const char *NON_URL_SAFE_OUTPUT_MAPPING = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static const char *URL_SAFE_OUTPUT_MAPPING = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

// 256-byte O(1) lookup table to eliminate branch mispredictions during decoding
static const uint8_t DECODE_TABLE[256] = {
    ['A'] = 0,  ['B'] = 1,  ['C'] = 2,  ['D'] = 3,  ['E'] = 4,  ['F'] = 5,
    ['G'] = 6,  ['H'] = 7,  ['I'] = 8,  ['J'] = 9,  ['K'] = 10, ['L'] = 11,
    ['M'] = 12, ['N'] = 13, ['O'] = 14, ['P'] = 15, ['Q'] = 16, ['R'] = 17,
    ['S'] = 18, ['T'] = 19, ['U'] = 20, ['V'] = 21, ['W'] = 22, ['X'] = 23,
    ['Y'] = 24, ['Z'] = 25,
    ['a'] = 26, ['b'] = 27, ['c'] = 28, ['d'] = 29, ['e'] = 30, ['f'] = 31,
    ['g'] = 32, ['h'] = 33, ['i'] = 34, ['j'] = 35, ['k'] = 36, ['l'] = 37,
    ['m'] = 38, ['n'] = 39, ['o'] = 40, ['p'] = 41, ['q'] = 42, ['r'] = 43,
    ['s'] = 44, ['t'] = 45, ['u'] = 46, ['v'] = 47, ['w'] = 48, ['x'] = 49,
    ['y'] = 50, ['z'] = 51,
    ['0'] = 52, ['1'] = 53, ['2'] = 54, ['3'] = 55, ['4'] = 56, ['5'] = 57,
    ['6'] = 58, ['7'] = 59, ['8'] = 60, ['9'] = 61,
    ['+'] = 62, ['-'] = 62,
    ['/'] = 63, ['_'] = 63,
    ['='] = 0
};

// Helper to convert character to actual old index
// O(1) lookup table helper that avoids branch misprediction and if-else chains
// Marked as static inline to keep linkage internal and eliminate function overhead in the hot loop.
static inline uint8_t base64_char_to_val(char c) {
    return DECODE_TABLE[(uint8_t)c];
}

size_t base64_encode(const void *input, size_t length, char encoded[], bool url_safe) {
    const uint8_t *input_bytes = (const uint8_t *)input;

    size_t output_i = 0;
    size_t input_i = 0;

    const char *MAPPING = url_safe ? URL_SAFE_OUTPUT_MAPPING : NON_URL_SAFE_OUTPUT_MAPPING;

    // Process all complete 3-byte blocks without per-iteration bounds checks
    // This is done so the cpu and unroll the hot path
    size_t full_chunks_end = (length / 3) * 3; // If they input "Hello" it will only read 3 bytes "Hel", "lo" gets handled below (remaining)
    for (; input_i < full_chunks_end; input_i += CHUNK_SIZE, output_i += DECODE_CHUNK_SIZE) {
        uint8_t char1 = input_bytes[input_i + 0];
        uint8_t char2 = input_bytes[input_i + 1];
        uint8_t char3 = input_bytes[input_i + 2];

        uint32_t buffer = ((uint32_t)char1 << 16) | ((uint32_t)char2 << 8) | ((uint32_t)char3 << 0);

        encoded[output_i + 0] = MAPPING[(buffer >> 18) & 0x3F];
        encoded[output_i + 1] = MAPPING[(buffer >> 12) & 0x3F];
        encoded[output_i + 2] = MAPPING[(buffer >> 6)  & 0x3F];
        encoded[output_i + 3] = MAPPING[(buffer >> 0)  & 0x3F];
    }

    // Check if padding is required by doing (length - bytes read)
    size_t remaining = length - input_i;
    if (remaining == 1) { // Requires 2 padding '=='
        uint32_t buffer = (uint32_t)input_bytes[input_i] << 16;
        encoded[output_i + 0] = MAPPING[(buffer >> 18) & 0x3F];
        encoded[output_i + 1] = MAPPING[(buffer >> 12) & 0x3F];
        encoded[output_i + 2] = '=';
        encoded[output_i + 3] = '=';
        output_i += 4;
    } else if (remaining == 2) { // Requires 1 padding '='
        uint32_t buffer = ((uint32_t)input_bytes[input_i + 0] << 16) |
                          ((uint32_t)input_bytes[input_i + 1] << 8);
        encoded[output_i + 0] = MAPPING[(buffer >> 18) & 0x3F];
        encoded[output_i + 1] = MAPPING[(buffer >> 12) & 0x3F];
        encoded[output_i + 2] = MAPPING[(buffer >> 6)  & 0x3F];
        encoded[output_i + 3] = '=';
        output_i += 4;
    }

    // Null Terminate the string
    encoded[output_i] = '\0';

    return output_i;
}

size_t base64_decode(const char encoded[], size_t length, void *decoded) {
    if (length == 0 || length % 4 != 0) return 0;

    uint8_t *out_bytes = (uint8_t *)decoded;
    uint64_t output_i = 0;

    for (size_t input_i = 0; input_i < length; input_i += DECODE_CHUNK_SIZE, output_i += CHUNK_SIZE) {
        // Get first four b64 characters
        uint8_t char1 = base64_char_to_val(encoded[input_i + 0]);
        uint8_t char2 = base64_char_to_val(encoded[input_i + 1]);
        uint8_t char3 = base64_char_to_val(encoded[input_i + 2]);
        uint8_t char4 = base64_char_to_val(encoded[input_i + 3]);

        // Turn it back into a 24-bit buffer
        uint32_t buffer = ((uint32_t)char1 << 18) | ((uint32_t)char2 << 12) | ((uint32_t)char3 << 6) | ((uint32_t)char4 << 0);

        // Read back as 3 bytes and turn it into its original base64 mapping index
        out_bytes[output_i + 0] = (buffer >> 16);
        out_bytes[output_i + 1] = (buffer >> 8);
        out_bytes[output_i + 2] = (buffer >> 0);
    }

    // Remove padding from the output length
    if (encoded[length - 1] == '=') output_i--;
    if (length >= 2 && encoded[length - 2] == '=') output_i--;

    return (size_t)output_i;
}