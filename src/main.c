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