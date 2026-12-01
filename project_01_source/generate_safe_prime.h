#ifndef GENERATE_SAFE_PRIME_H
#define GENERATE_SAFE_PRIME_H

#include "bigint.h"
#include "prng.h"

/**
 * @file generate_safe_prime.h
 * @brief Module kiểm tra nguyên tố Miller-Rabin (64 vòng) và sinh số nguyên tố an toàn
 * (Safe Prime p = 2q + 1) sử dụng bộ sinh số giả ngẫu nhiên SHAKE128 (prng.h).
 */

inline namespace Crypto {

// Danh sách 168 số nguyên tố nhỏ lẻ đầu tiên (< 1000) phục vụ sàng lọc nhanh
static constexpr uint32_t SMALL_PRIMES[] = {
    3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73,
    79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157,
    163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239,
    241, 251, 257, 263, 269, 271, 277, 281, 283, 293, 307, 311, 313, 317, 331,
    337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409, 419, 421,
    431, 433, 439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509,
    521, 523, 541, 547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613,
    617, 619, 631, 641, 643, 647, 653, 659, 661, 673, 677, 683, 691, 701, 709,
    719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797, 809, 811, 821,
    823, 827, 829, 839, 853, 857, 859, 863, 877, 881, 883, 887, 907, 911, 919,
    929, 937, 941, 947, 953, 967, 971, 977, 983, 991, 997
};
static constexpr size_t NUM_SMALL_PRIMES = sizeof(SMALL_PRIMES) / sizeof(SMALL_PRIMES[0]);

// Số vòng kiểm tra Miller-Rabin mặc định: 64 vòng giúp xác suất sai (hợp số vượt qua phép thử)
// giảm xuống tối đa (1/4)^64 = 2^-128, đảm bảo xác suất là số nguyên tố cao nhất theo chuẩn mật mã.
static constexpr size_t MILLER_RABIN_ROUNDS = 64;

// =============================================================================
// 1. Khởi tạo bộ sinh số giả ngẫu nhiên SHAKE128 (prng.h) và sinh big_int
// =============================================================================

/**
 * @brief Khởi tạo hạt giống (seed) cho prng_ctx bằng nguồn entropy hệ thống (randombytes).
 */
inline void init_prng(prng_ctx *ctx)
{
    uint8_t seed[32];
    randombytes(seed, sizeof(seed));
    prng_seed(ctx, seed, sizeof(seed));
}

/**
 * @brief Lấy bộ sinh prng_ctx mặc định (tự động khởi tạo lần đầu).
 */
inline prng_ctx *get_default_prng()
{
    static prng_ctx default_ctx;
    static bool initialized = false;
    if (!initialized)
    {
        init_prng(&default_ctx);
        initialized = true;
    }
    return &default_ctx;
}

/**
 * @brief Sinh một số nguyên lớn ngẫu nhiên có độ dài tối đa bitsize bit từ prng_ctx.
 */
template <size_t BITS = BIGINT_BITS>
BigInt<BITS> get_random_bigint(prng_ctx *ctx, size_t bitsize = BITS)
{
    if (!ctx) ctx = get_default_prng();

    BigInt<BITS> res;
    if (bitsize == 0) return res;
    if (bitsize > BITS) bitsize = BITS;

    size_t words = (bitsize + 63) / 64;
    for (size_t i = 0; i < words; ++i)
    {
        res.digits[i] = prng_next_u64(ctx);
    }

    if (bitsize % 64 != 0)
    {
        res.digits[words - 1] &= (1ULL << (bitsize % 64)) - 1;
    }
    return res;
}

template <size_t BITS = BIGINT_BITS>
inline BigInt<BITS> get_random_bigint(size_t bitsize = BITS)
{
    return get_random_bigint<BITS>(get_default_prng(), bitsize);
}

// =============================================================================
// 2. Tiền sàng lọc số nguyên tố nhỏ & Kiểm tra nguyên tố Miller-Rabin (64 vòng)
// =============================================================================

/**
 * @brief Tính nhanh n % m với m là số nguyên 32-bit.
 */
template <size_t BITS>
inline uint32_t mod_small(const BigInt<BITS> &n, uint32_t m)
{
    uint64_t rem = 0;
    for (int i = static_cast<int>(BigInt<BITS>::NUM_WORDS) - 1; i >= 0; --i)
    {
        rem = ((static_cast<unsigned __int128>(rem) << 64) | n.digits[i]) % m;
    }
    return static_cast<uint32_t>(rem);
}

/**
 * @brief Kiểm tra nhanh xem n có chia hết cho số nguyên tố nhỏ nào (< 1000) hay không.
 */
template <size_t BITS>
bool trial_division(const BigInt<BITS> &n)
{
    for (size_t i = 0; i < NUM_SMALL_PRIMES; ++i)
    {
        uint32_t p = SMALL_PRIMES[i];
        if (mod_small(n, p) == 0)
        {
            return (n == BigInt<BITS>(p));
        }
    }
    return true;
}

/**
 * @brief Thực hiện 1 vòng kiểm tra Miller-Rabin với cơ số a cho số lẻ n (n - 1 = 2^s * d).
 */
template <size_t BITS>
bool miller_rabin_base(const BigInt<BITS> &n, const BigInt<BITS> &d, size_t s, const BigInt<BITS> &a)
{
    BigInt<BITS> one(1);
    BigInt<BITS> n_minus_1 = n - one;
    BigInt<BITS> x = ExpMod(a, d, n);

    if (x == one || x == n_minus_1)
    {
        return true;
    }

    for (size_t i = 1; i < s; ++i)
    {
        x = MultMod(x, x, n);
        if (x == n_minus_1) return true;
        if (x == one) return false;
    }
    return false;
}

/**
 * @brief Thuật toán kiểm tra tính nguyên tố xác suất Miller-Rabin.
 * Thực hiện `rounds` (mặc định 64) vòng kiểm tra độc lập với cơ số ngẫu nhiên a trong [2, n - 2].
 * Xác suất một hợp số vượt qua 64 vòng kiểm tra là <= (1/4)^64 = 2^-128.
 */
template <size_t BITS>
bool miller_rabin(const BigInt<BITS> &n, size_t rounds = MILLER_RABIN_ROUNDS, prng_ctx *ctx = nullptr)
{
    if (!ctx) ctx = get_default_prng();

    if (n < BigInt<BITS>(2)) return false;
    if (n == BigInt<BITS>(2) || n == BigInt<BITS>(3)) return true;
    if (n.is_even() || !trial_division(n)) return false;

    // Phân tích n - 1 = 2^s * d (với d lẻ)
    BigInt<BITS> d = n - BigInt<BITS>(1);
    size_t s = 0;
    while (d.is_even())
    {
        d.shift_right_1();
        s++;
    }

    size_t n_len = n.bit_length();
    BigInt<BITS> two(2);
    BigInt<BITS> n_minus_2 = n - two;

    for (size_t r = 0; r < rounds; ++r)
    {
        BigInt<BITS> a;
        do
        {
            a = get_random_bigint<BITS>(ctx, n_len);
        } while (a < two || a > n_minus_2);

        if (!miller_rabin_base(n, d, s, a))
        {
            return false;
        }
    }

    return true;
}

// =============================================================================
// 3. Hàm sinh số nguyên tố an toàn (Safe Prime Generation)
// =============================================================================

/**
 * @brief Sinh số nguyên tố lớn an toàn (Safe Prime) p = 2q + 1 có độ dài bitsize bit,
 * trong đó cả p và q = (p - 1)/2 đều vượt qua 64 vòng kiểm tra Miller-Rabin (Yêu cầu Lab 01 - Mục 2.2).
 */
template <size_t BITS = BIGINT_BITS>
BigInt<BITS> generate_safe_prime(prng_ctx *ctx, size_t bitsize = BITS, size_t rounds = MILLER_RABIN_ROUNDS)
{
    if (!ctx) ctx = get_default_prng();
    if (bitsize < 3) return BigInt<BITS>(5);
    if (bitsize == 3) return BigInt<BITS>(7);
    if (bitsize > BITS) bitsize = BITS;

    size_t q_bitsize = bitsize - 1;
    BigInt<BITS> one(1);
    BigInt<BITS> two(2);
    BigInt<BITS> six(6);

    while (true)
    {
        // 1. Sinh ứng viên q có độ dài (bitsize - 1) bit từ PRNG SHAKE128
        BigInt<BITS> q = get_random_bigint<BITS>(ctx, q_bitsize);
        q.set_bit(0, true);
        q.set_bit(q_bitsize - 1, true);
        if (q_bitsize >= 2)
        {
            q.set_bit(q_bitsize - 2, true);
        }

        // 2. Căn chỉnh q ≡ 5 (mod 6) để cả q và p = 2q + 1 không chia hết cho 2 và 3
        uint32_t rem6 = mod_small(q, 6);
        if (rem6 == 1)
        {
            q += BigInt<BITS>(4);
        }
        else if (rem6 == 3)
        {
            q += two;
        }

        // Tính bảng số dư q % SMALL_PRIMES[i]
        uint32_t rem[NUM_SMALL_PRIMES];
        for (size_t i = 0; i < NUM_SMALL_PRIMES; ++i)
        {
            rem[i] = mod_small(q, SMALL_PRIMES[i]);
        }

        // 3. Duyệt bước nhảy q += 6 kết hợp sàng lọc số dư nhanh cho cả q và p = 2q + 1
        for (size_t step = 0; step < 4096 && q.bit_length() <= q_bitsize; ++step)
        {
            bool composite = false;
            for (size_t i = 1; i < NUM_SMALL_PRIMES; ++i)
            {
                uint32_t r = SMALL_PRIMES[i];
                uint32_t rq = rem[i];
                if ((rq == 0 || (rq << 1) + 1 == r) && q != BigInt<BITS>(r))
                {
                    composite = true;
                    break;
                }
            }

            if (!composite)
            {
                // 4. Kiểm tra nhanh p cơ số 2, sau đó kiểm tra đủ 64 vòng Miller-Rabin cho cả q và p
                BigInt<BITS> p = (q << 1) + one;
                if (miller_rabin_base(p, q, 1, two) &&
                    miller_rabin(q, rounds, ctx) &&
                    miller_rabin(p, rounds, ctx))
                {
                    return p;
                }
            }

            q += six;
            for (size_t i = 1; i < NUM_SMALL_PRIMES; ++i)
            {
                uint32_t r = SMALL_PRIMES[i];
                uint32_t next_r = rem[i] + 6;
                rem[i] = (next_r >= r) ? (next_r - r) : next_r;
            }
        }
    }
}

template <size_t BITS = BIGINT_BITS>
inline BigInt<BITS> generate_safe_prime(size_t bitsize = BITS, size_t rounds = MILLER_RABIN_ROUNDS)
{
    return generate_safe_prime<BITS>(get_default_prng(), bitsize, rounds);
}

} // namespace Crypto

#endif // GENERATE_SAFE_PRIME_H
