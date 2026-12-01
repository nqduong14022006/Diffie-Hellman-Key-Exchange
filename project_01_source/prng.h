#ifndef PRNG_H
#define PRNG_H

#include <cstdint>
#include <random>

/**
 * @file prng.h
 * @brief Bộ sinh số giả ngẫu nhiên mật mã (CSPRNG) dựa trên SHAKE128 (FIPS 202).
 */

static constexpr unsigned int SHAKE128_RATE = 168;

struct keccak_state
{
    uint64_t s[25];
    unsigned int pos;
};

struct prng_ctx
{
    keccak_state sponge;
};

namespace detail {

static constexpr uint64_t KECCAK_RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL, 0x8000000080008000ULL,
    0x000000000000808bULL, 0x0000000080000001ULL, 0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008aULL, 0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL, 0x000000000000800aULL, 0x800000008000000aULL,
    0x8000000080008081ULL, 0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};

static constexpr unsigned int KECCAK_RHO[24] = {
    1,  3,  6, 10, 15, 21, 28, 36, 45, 55,  2, 14,
    27, 41, 56,  8, 25, 43, 62, 18, 39, 61, 20, 44
};

static constexpr unsigned int KECCAK_PI[24] = {
    10,  7, 11, 17, 18, 3,  5, 16,  8, 21, 24, 4,
    15, 23, 19, 13, 12, 2, 20, 14, 22,  9,  6, 1
};

inline uint64_t rol64(uint64_t x, unsigned int s)
{
    return (x << s) | (x >> (64 - s));
}

inline void keccak_f1600(uint64_t st[25])
{
    for (int round = 0; round < 24; ++round)
    {
        uint64_t bc[5];
        for (int i = 0; i < 5; ++i)
        {
            bc[i] = st[i] ^ st[i + 5] ^ st[i + 10] ^ st[i + 15] ^ st[i + 20];
        }

        for (int i = 0; i < 5; ++i)
        {
            uint64_t t = bc[(i + 4) % 5] ^ rol64(bc[(i + 1) % 5], 1);
            for (int j = 0; j < 25; j += 5)
            {
                st[j + i] ^= t;
            }
        }

        uint64_t t = st[1];
        for (int i = 0; i < 24; ++i)
        {
            unsigned int j = KECCAK_PI[i];
            uint64_t tmp = st[j];
            st[j] = rol64(t, KECCAK_RHO[i]);
            t = tmp;
        }

        for (int j = 0; j < 25; j += 5)
        {
            for (int i = 0; i < 5; ++i)
            {
                bc[i] = st[j + i];
            }
            for (int i = 0; i < 5; ++i)
            {
                st[j + i] ^= (~bc[(i + 1) % 5]) & bc[(i + 2) % 5];
            }
        }

        st[0] ^= KECCAK_RC[round];
    }
}

} // namespace detail

inline void shake128_init(keccak_state *state)
{
    for (int i = 0; i < 25; ++i)
    {
        state->s[i] = 0;
    }
    state->pos = 0;
}

inline void shake128_absorb(keccak_state *state, const uint8_t *in, size_t inlen)
{
    unsigned int pos = state->pos;
    while (pos + inlen >= SHAKE128_RATE)
    {
        for (unsigned int i = pos; i < SHAKE128_RATE; ++i)
        {
            state->s[i / 8] ^= static_cast<uint64_t>(*in++) << (8 * (i % 8));
        }
        inlen -= SHAKE128_RATE - pos;
        detail::keccak_f1600(state->s);
        pos = 0;
    }
    for (unsigned int i = pos; i < pos + inlen; ++i)
    {
        state->s[i / 8] ^= static_cast<uint64_t>(*in++) << (8 * (i % 8));
    }
    state->pos = static_cast<unsigned int>(pos + inlen);
}

inline void shake128_finalize(keccak_state *state)
{
    state->s[state->pos / 8] ^= static_cast<uint64_t>(0x1F) << (8 * (state->pos % 8));
    state->s[SHAKE128_RATE / 8 - 1] ^= 1ULL << 63;
    state->pos = SHAKE128_RATE;
}

inline void shake128_squeeze(uint8_t *out, size_t outlen, keccak_state *state)
{
    unsigned int pos = state->pos;
    while (outlen > 0)
    {
        if (pos == SHAKE128_RATE)
        {
            detail::keccak_f1600(state->s);
            pos = 0;
        }
        unsigned int i = pos;
        for (; i < SHAKE128_RATE && i < pos + outlen; ++i)
        {
            *out++ = static_cast<uint8_t>(state->s[i / 8] >> (8 * (i % 8)));
        }
        outlen -= i - pos;
        pos = i;
    }
    state->pos = pos;
}

/**
 * @brief Sinh mảng byte ngẫu nhiên từ nguồn entropy phần cứng / hệ điều hành (std::random_device).
 */
inline void randombytes(uint8_t *out, size_t outlen)
{
    std::random_device rd;
    for (size_t i = 0; i < outlen; ++i)
    {
        out[i] = static_cast<uint8_t>(rd());
    }
}

inline void prng_seed(prng_ctx *ctx, const uint8_t *seed, size_t seedlen)
{
    shake128_init(&ctx->sponge);
    shake128_absorb(&ctx->sponge, seed, seedlen);
    shake128_finalize(&ctx->sponge);
}

inline uint16_t prng_next_u16(prng_ctx *ctx)
{
    uint8_t buf[2];
    shake128_squeeze(buf, sizeof(buf), &ctx->sponge);
    return static_cast<uint16_t>(buf[0]) | (static_cast<uint16_t>(buf[1]) << 8);
}

inline uint32_t prng_next_u32(prng_ctx *ctx)
{
    uint8_t buf[4];
    shake128_squeeze(buf, sizeof(buf), &ctx->sponge);
    return static_cast<uint32_t>(buf[0]) |
           (static_cast<uint32_t>(buf[1]) << 8) |
           (static_cast<uint32_t>(buf[2]) << 16) |
           (static_cast<uint32_t>(buf[3]) << 24);
}

inline uint64_t prng_next_u64(prng_ctx *ctx)
{
    uint8_t buf[8];
    shake128_squeeze(buf, sizeof(buf), &ctx->sponge);
    uint64_t ret = 0;
    for (size_t i = 0; i < 8; ++i)
    {
        ret |= static_cast<uint64_t>(buf[i]) << (8 * i);
    }
    return ret;
}

#endif // PRNG_H
