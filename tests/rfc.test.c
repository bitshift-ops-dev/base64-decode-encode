#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/base64.h"

static void test_roundtrip(const char *raw, size_t len, const char *expected_b64, bool url_safe) {
    char encoded[base64_encode_len(len)];
    base64_encode(raw, len, encoded, url_safe);
    assert(strcmp(encoded, expected_b64) == 0);

    size_t enc_len = strlen(encoded);
    char decoded[base64_decode_len(enc_len)];
    base64_decode(encoded, enc_len, decoded);
    assert(memcmp(decoded, raw, len) == 0);
}

int main(void) {
    // 1. RFC 4648 official test vectors (covers 0, 1, and 2 '=' padding)
    test_roundtrip("",       0, "",         false);
    test_roundtrip("f",      1, "Zg==",     false);
    test_roundtrip("fo",     2, "Zm8=",     false);
    test_roundtrip("foo",    3, "Zm9v",     false);
    test_roundtrip("foob",   4, "Zm9vYg==", false);
    test_roundtrip("fooba",  5, "Zm9vYmE=", false);
    test_roundtrip("foobar", 6, "Zm9vYmFy", false);

    // 2. Standard (+/) vs URL-safe (-_) alphabet check (bytes 0xFB, 0xFF -> "+/8=" or "-_8=")
    const char special_bytes[] = { (char)0xFB, (char)0xFF };
    test_roundtrip(special_bytes, 2, "+/8=", false);
    test_roundtrip(special_bytes, 2, "-_8=", true);

    // 3. Binary data with embedded null bytes
    const char binary_data[] = { 'A', '\0', 'B', '\0' };
    test_roundtrip(binary_data, 4, "QQBCAA==", false);

    printf("All tests passed!\n");
    return 0;
}
