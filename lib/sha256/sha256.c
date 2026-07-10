/**
 * @file sha256.c
 * @brief Minimal SHA-256 implementation (FIPS 180-4)
 *
 * Reference: https://csrc.nist.gov/publications/detail/fips/180/4/final
 *
 * This implementation prioritizes clarity and correctness over speed.
 * No dynamic allocation. Suitable for bare-metal Cortex-M targets.
 */

#include "sha256.h"

/*--------------------------------------------------------------------------
 * SHA-256 Constants (first 32 bits of fractional parts of cube roots
 * of the first 64 primes)
 *------------------------------------------------------------------------*/
static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

/*--------------------------------------------------------------------------
 * Bitwise operations
 *------------------------------------------------------------------------*/
#define ROTR(x, n)  (((x) >> (n)) | ((x) << (32 - (n))))
#define CH(x,y,z)   (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x,y,z)  (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define SIGMA0(x)    (ROTR(x, 2) ^ ROTR(x,13) ^ ROTR(x,22))
#define SIGMA1(x)    (ROTR(x, 6) ^ ROTR(x,11) ^ ROTR(x,25))
#define sigma0(x)    (ROTR(x, 7) ^ ROTR(x,18) ^ ((x) >> 3))
#define sigma1(x)    (ROTR(x,17) ^ ROTR(x,19) ^ ((x) >> 10))

/*--------------------------------------------------------------------------
 * Process a single 512-bit (64-byte) block
 *------------------------------------------------------------------------*/
static void sha256_transform(uint32_t state[8], const uint8_t block[64])
{
    uint32_t W[64];
    uint32_t a, b, c, d, e, f, g, h;
    uint32_t T1, T2;
    int i;

    /* Prepare message schedule W[0..63] */
    for (i = 0; i < 16; i++) {
        W[i] = ((uint32_t)block[i * 4 + 0] << 24)
             | ((uint32_t)block[i * 4 + 1] << 16)
             | ((uint32_t)block[i * 4 + 2] <<  8)
             | ((uint32_t)block[i * 4 + 3]);
    }
    for (i = 16; i < 64; i++) {
        W[i] = sigma1(W[i - 2]) + W[i - 7] + sigma0(W[i - 15]) + W[i - 16];
    }

    /* Initialize working variables */
    a = state[0]; b = state[1]; c = state[2]; d = state[3];
    e = state[4]; f = state[5]; g = state[6]; h = state[7];

    /* 64 rounds of compression */
    for (i = 0; i < 64; i++) {
        T1 = h + SIGMA1(e) + CH(e, f, g) + K[i] + W[i];
        T2 = SIGMA0(a) + MAJ(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + T1;
        d = c;
        c = b;
        b = a;
        a = T1 + T2;
    }

    /* Add compressed chunk to current hash value */
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

/*--------------------------------------------------------------------------
 * Public API
 *------------------------------------------------------------------------*/

void sha256_init(sha256_ctx_t *ctx)
{
    /* Initial hash values (first 32 bits of fractional parts of
     * square roots of the first 8 primes) */
    ctx->state[0] = 0x6a09e667;
    ctx->state[1] = 0xbb67ae85;
    ctx->state[2] = 0x3c6ef372;
    ctx->state[3] = 0xa54ff53a;
    ctx->state[4] = 0x510e527f;
    ctx->state[5] = 0x9b05688c;
    ctx->state[6] = 0x1f83d9ab;
    ctx->state[7] = 0x5be0cd19;
    ctx->bitcount = 0;
}

void sha256_update(sha256_ctx_t *ctx, const uint8_t *data, size_t len)
{
    size_t buffered = (size_t)((ctx->bitcount / 8) % SHA256_BLOCK_SIZE);
    size_t remaining;

    ctx->bitcount += (uint64_t)len * 8;

    /* If we have buffered data, try to complete a block */
    if (buffered > 0) {
        remaining = SHA256_BLOCK_SIZE - buffered;
        if (len < remaining) {
            /* Not enough to complete a block — just buffer it */
            for (size_t i = 0; i < len; i++) {
                ctx->buffer[buffered + i] = data[i];
            }
            return;
        }
        /* Complete the block */
        for (size_t i = 0; i < remaining; i++) {
            ctx->buffer[buffered + i] = data[i];
        }
        sha256_transform(ctx->state, ctx->buffer);
        data += remaining;
        len -= remaining;
    }

    /* Process full blocks directly from input */
    while (len >= SHA256_BLOCK_SIZE) {
        sha256_transform(ctx->state, data);
        data += SHA256_BLOCK_SIZE;
        len -= SHA256_BLOCK_SIZE;
    }

    /* Buffer any remaining bytes */
    for (size_t i = 0; i < len; i++) {
        ctx->buffer[i] = data[i];
    }
}

void sha256_final(sha256_ctx_t *ctx, uint8_t digest[SHA256_DIGEST_SIZE])
{
    size_t buffered = (size_t)((ctx->bitcount / 8) % SHA256_BLOCK_SIZE);
    uint8_t pad[SHA256_BLOCK_SIZE];
    size_t i;

    /* Pad with 0x80 followed by zeros */
    ctx->buffer[buffered++] = 0x80;

    if (buffered > 56) {
        /* Not enough room for length — pad this block and process */
        while (buffered < SHA256_BLOCK_SIZE) {
            ctx->buffer[buffered++] = 0x00;
        }
        sha256_transform(ctx->state, ctx->buffer);
        buffered = 0;
    }

    /* Pad with zeros up to the length field */
    while (buffered < 56) {
        ctx->buffer[buffered++] = 0x00;
    }

    /* Append bit length as 64-bit big-endian */
    ctx->buffer[56] = (uint8_t)(ctx->bitcount >> 56);
    ctx->buffer[57] = (uint8_t)(ctx->bitcount >> 48);
    ctx->buffer[58] = (uint8_t)(ctx->bitcount >> 40);
    ctx->buffer[59] = (uint8_t)(ctx->bitcount >> 32);
    ctx->buffer[60] = (uint8_t)(ctx->bitcount >> 24);
    ctx->buffer[61] = (uint8_t)(ctx->bitcount >> 16);
    ctx->buffer[62] = (uint8_t)(ctx->bitcount >>  8);
    ctx->buffer[63] = (uint8_t)(ctx->bitcount);

    sha256_transform(ctx->state, ctx->buffer);

    /* Produce the final hash value (big-endian) */
    for (i = 0; i < 8; i++) {
        digest[i * 4 + 0] = (uint8_t)(ctx->state[i] >> 24);
        digest[i * 4 + 1] = (uint8_t)(ctx->state[i] >> 16);
        digest[i * 4 + 2] = (uint8_t)(ctx->state[i] >>  8);
        digest[i * 4 + 3] = (uint8_t)(ctx->state[i]);
    }

    /* Suppress unused variable warning */
    (void)pad;
}

void sha256_hash(const uint8_t *data, size_t len, uint8_t digest[SHA256_DIGEST_SIZE])
{
    sha256_ctx_t ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, digest);
}
