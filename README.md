# Zero Dependency Base 64 Encoder and Decoder in C11

A lightweight, RFC 4648-compliant Base64 encoder and decoder written in C11 with support for both standard (`+/=`) and URL-safe (`-_=`) alphabets. Uses only standard C11 headers (`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`)

## Features
- **RFC 4648 Compliant:** Supports standard Base64 and URL-safe Base64 encoding/decoding.
- **Binary-Safe:** Accepts `void *` buffers with explicit lengths (handles structs and binary data).
- **Zero External Dependencies:** Pure C11 with CMake and CTest + AddressSanitizer test integration.

## How to Build / Use the Library
**With unit tests:**
```sh
cmake -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
**Without unit tests:**
```sh
cmake -B build -DBUILD_TESTS=OFF
cmake --build build
```
**Benchmark:**
```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_BENCH=ON
cmake --build build-release
./build-release/bench_base64
```

**Sample Code:**
```c
#include "base64.h"
#include <string.h>
#include <stdio.h>

int main(void) {
    const char *message = "I am a secret message!";
    size_t message_len = strlen(message);

    char encoded[base64_encode_len(message_len)];
    size_t encoded_len = base64_encode(message, message_len, encoded, false); // No URL Safe Encoding
    
    char decoded[base64_decode_len(encoded_len)];
    base64_decode(encoded, encoded_len, decoded);

    printf("Encoded: %s\nDecoded: %s\n", encoded, decoded);

    return 0;
}
```

## API Reference
- `size_t base64_encode_len(size_t len)` — Returns the minimum buffer size (including `'\0'`) required to encode `len` bytes.
- `size_t base64_decode_len(size_t len)` — Returns the maximum buffer size (including `'\0'`) required to decode a Base64 string of length `len`.
- `size_t base64_encode(const void *input, size_t length, char *encoded, bool url_safe)` — Encodes `length` raw bytes into a null-terminated Base64 string and returns the encoded string length.
- `size_t base64_decode(const char *encoded, size_t length, void *decoded)` — Decodes `length` Base64 characters into raw bytes and returns the number of decoded bytes written.