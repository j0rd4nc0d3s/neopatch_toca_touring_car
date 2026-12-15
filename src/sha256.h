/* sha256.h - small, dependency-free SHA-256 (FIPS 180-4), used to recognise the game exe. */
#ifndef TF_SHA256_H
#define TF_SHA256_H
#include <stddef.h>
#include <stdint.h>

void tf_sha256(const uint8_t *data, size_t n, uint8_t out[32]);
/* Lowercase hex of a digest, NUL-terminated. */
void tf_hex(const uint8_t digest[32], char out[65]);

#endif
