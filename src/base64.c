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

// Helper to convert character to actual old index
uint8_t base64_char_to_val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';          // 0 - 25
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;     // 26 - 51
    if (c >= '0' && c <= '9') return c - '0' + 52;     // 52 - 61
    if (c == '-' || c == '+') return 62;               // 62
    if (c == '_' || c == '/') return 63;               // 63
    return 0;
}

size_t base64_encode(const void *input, size_t length, char encoded[], bool url_safe) {
    uint8_t *input_bytes = (uint8_t *)input;
    uint64_t output_i = 0;

    const char *MAPPING = url_safe ? URL_SAFE_OUTPUT_MAPPING : NON_URL_SAFE_OUTPUT_MAPPING;
    for (size_t input_i = 0; input_i < length; input_i += CHUNK_SIZE, output_i += DECODE_CHUNK_SIZE) {
        // 3 chunk characters
        uint8_t char1 = input_bytes[input_i + 0];
        uint8_t char2 = (input_i + 1 < length) ? input_bytes[input_i + 1] : 0;
        uint8_t char3 = (input_i + 2 < length) ? input_bytes[input_i + 2] : 0;

        // 32-bit triple char buffer
        uint32_t buffer = ((uint32_t)char1 << 16) | ((uint32_t)char2 << 8) | ((uint32_t)char3 << 0);

        // Apply output characters and apply padding to the 2 right-most buffer outputs
        encoded[output_i + 0] = MAPPING[(buffer >> 18) & 0x3F];
        encoded[output_i + 1] = MAPPING[(buffer >> 12) & 0x3F];
        encoded[output_i + 2] = (input_i + 1 < length) ? MAPPING[(buffer >> 6) & 0x3F] : '=';
        encoded[output_i + 3] = (input_i + 2 < length) ? MAPPING[(buffer >> 0) & 0x3F] : '=';
    }

    // Null terminate it to prevent issues with reading strings
    encoded[output_i] = '\0';

    return (size_t)output_i;
}

size_t base64_decode(const char encoded[], size_t length, void *decoded) {
    if (length == 0) return 0;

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