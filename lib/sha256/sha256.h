/**
 * @file sha256.h
 * @brief Minimal SHA-256 implementation (FIPS 180-4)
 *
 * Designed for bare-metal embedded use. No dynamic allocation,
 * no external dependencies.
 */

#ifndef SHA256_H
#define SHA256_H

#include <stdint.h>
#include <stddef.h>

#define SHA256_BLOCK_SIZE   64   /* 512 bits */
#define SHA256_DIGEST_SIZE  32   /* 256 bits */

typedef struct {
    uint32_t state[8];              /* Hash state (H0..H7) */
    uint64_t bitcount;              /* Total bits processed */
    uint8_t  buffer[SHA256_BLOCK_SIZE]; /* Partial block buffer */
} sha256_ctx_t;

/**
 * @brief Initialize SHA-256 context with initial hash values.
 */
void sha256_init(sha256_ctx_t *ctx);

/**
 * @brief Feed data into the SHA-256 hash.
 * @param ctx   SHA-256 context.
 * @param data  Pointer to input data.
 * @param len   Length of input data in bytes.
 */
void sha256_update(sha256_ctx_t *ctx, const uint8_t *data, size_t len);

/**
 * @brief Finalize hash and produce the 32-byte digest.
 * @param ctx    SHA-256 context.
 * @param digest Output buffer (must be at least 32 bytes).
 */
void sha256_final(sha256_ctx_t *ctx, uint8_t digest[SHA256_DIGEST_SIZE]);

/**
 * @brief Convenience: hash a complete buffer in one call.
 * @param data   Input data.
 * @param len    Length of input data in bytes.
 * @param digest Output buffer (must be at least 32 bytes).
 */
void sha256_hash(const uint8_t *data, size_t len, uint8_t digest[SHA256_DIGEST_SIZE]);

#endif /* SHA256_H */
