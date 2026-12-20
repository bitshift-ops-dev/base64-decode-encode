#pragma once
// Headers
#include <stddef.h>
#include <stdbool.h>

#if defined(__GNUC__) || defined(__clang__)
#  define MAYBE_UNUSED __attribute__((unused))
#else
#  define MAYBE_UNUSED
#endif

// Methods
// Helpers to ensure there is no buffer overflows

/* Get the maximum length of an encoded base64 string */
MAYBE_UNUSED static inline size_t base64_encode_len(size_t length) {
    return (4 * (((length) + 2) / 3) + 1);
}
/* Get the maximum length of a decoded base64 string */
MAYBE_UNUSED static inline size_t base64_decode_len(size_t length) {
    return (3 * ((length) / 4) + 1);
}

// Normal Base64 Functions

/**
 * @brief Encodes raw bytes into a Null-Terminated Base64 String.
 * @returns Amount of bytes written.
 *
 * @param input The input to encode.
 * @param length The length of the encoded input (base64_encode_len)
 * @param encoded The encoded output
 * @param url_safe URL Safe Encoding
 */
size_t base64_encode(const void *input, size_t length, char encoded[], bool url_safe);
/**
 * @brief Decodes a Base64 String into raw bytes.
 * @returns Amount of bytes written.
 * 
 * @param encoded Encoded Base64 string
 * @param length The length of the deoced string (base64_decode_len)
 * @param decoded The decoded bytes.
 */
size_t base64_decode(const char encoded[], size_t length, void *decoded);