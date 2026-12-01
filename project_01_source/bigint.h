#ifndef BIGINT_TEMPLATE_H
#define BIGINT_TEMPLATE_H

#include <cstdint>
#include <iostream>
#include <string>

template <size_t BITS = 512>
struct BigInt
{
    static_assert(BITS > 0, "BITS phai lon hon 0!");
    static constexpr size_t TOTAL_BITS = BITS;
    static constexpr size_t NUM_WORDS = (BITS + 63) / 64;

    uint64_t digits[NUM_WORDS];

    // 1. Constructors & Khởi tạo
    // Constructor mặc định: khởi tạo toàn bộ bằng 0
    BigInt()
    {
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            digits[i] = 0;
        }
    }

    // Constructor khởi tạo từ một số nguyên 64-bit
    BigInt(uint64_t val)
    {
        digits[0] = val;
        for (size_t i = 1; i < NUM_WORDS; ++i)
        {
            digits[i] = 0;
        }
    }

    // Constructor khởi tạo từ chuỗi Hex
    explicit BigInt(const std::string &hex_str)
    {
        *this = from_hex(hex_str);
    }

    // Constructor từ chuỗi C-string Hex
    explicit BigInt(const char *hex_str)
    {
        *this = from_hex(std::string(hex_str));
    }

    // 2. Các hàm kiểm tra trạng thái (Status Checks)
    // Kiểm tra số 0
    bool is_zero() const
    {
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            if (digits[i] != 0) return false;
        }
        return true;
    }

    // Kiểm tra số 1
    bool is_one() const
    {
        if (digits[0] != 1) return false;
        for (size_t i = 1; i < NUM_WORDS; ++i)
        {
            if (digits[i] != 0) return false;
        }
        return true;
    }

    // Kiểm tra số lẻ
    bool is_odd() const
    {
        return (digits[0] & 1ULL) != 0;
    }

    // Kiểm tra số chẵn
    bool is_even() const
    {
        return !is_odd();
    }

    // 3. Thao tác trên từng bit
    // Lấy giá trị của bit tại vị trí idx (0 <= idx < BITS)
    bool get_bit(size_t idx) const
    {
        if (idx >= BITS) return false;
        return (digits[idx / 64] >> (idx % 64)) & 1ULL;
    }

    // Gán giá trị cho bit tại vị trí idx
    void set_bit(size_t idx, bool val = true)
    {
        if (idx >= BITS) return;
        if (val)
            digits[idx / 64] |= (1ULL << (idx % 64));
        else
            digits[idx / 64] &= ~(1ULL << (idx % 64));
    }

    // Đếm số bit thực tế (vị trí bit 1 cao nhất + 1)
    size_t bit_length() const
    {
        for (int i = (int)NUM_WORDS - 1; i >= 0; --i)
        {
            if (digits[i] != 0)
            {
                uint64_t w = digits[i];
#if defined(__GNUC__) || defined(__clang__)
                int lz = __builtin_clzll(w);
                return (size_t)(i + 1) * 64 - (size_t)lz;
#else
                size_t bits = (i + 1) * 64;
                while ((w & (1ULL << 63)) == 0)
                {
                    w <<= 1;
                    bits--;
                }
                return bits;
#endif
            }
        }
        return 0;
    }

    // 4. Dịch bit cơ bản (1 bit)
    // Dịch trái 1 bit, nạp in_bit vào LSB, trả về cờ tràn (carry) nếu bit MSB tràn ra ngoài
    bool shift_left_1(bool in_bit = false)
    {
        bool carry = in_bit;
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            bool next_carry = (digits[i] >> 63) & 1ULL;
            digits[i] = (digits[i] << 1) | (carry ? 1ULL : 0ULL);
            carry = next_carry;
        }
        return carry;
    }

    // Dịch phải 1 bit, nạp in_bit vào MSB, trả về cờ tràn bit LSB
    bool shift_right_1(bool in_bit = false)
    {
        bool carry = in_bit;
        for (int i = (int)NUM_WORDS - 1; i >= 0; --i)
        {
            bool next_carry = digits[i] & 1ULL;
            digits[i] = (digits[i] >> 1) | (carry ? (1ULL << 63) : 0ULL);
            carry = next_carry;
        }
        return carry;
    }

    // 5. Toán tử dịch bit nhiều vị trí
    friend BigInt operator<<(const BigInt &a, size_t shift)
    {
        if (shift >= BITS) return BigInt();
        BigInt res;
        size_t word_shift = shift / 64;
        size_t bit_shift = shift % 64;
        for (size_t i = word_shift; i < NUM_WORDS; ++i)
        {
            res.digits[i] |= (a.digits[i - word_shift] << bit_shift);
            if (bit_shift > 0 && i + 1 < NUM_WORDS)
            {
                res.digits[i + 1] |= (a.digits[i - word_shift] >> (64 - bit_shift));
            }
        }
        return res;
    }

    friend BigInt operator>>(const BigInt &a, size_t shift)
    {
        if (shift >= BITS) return BigInt();
        BigInt res;
        size_t word_shift = shift / 64;
        size_t bit_shift = shift % 64;
        for (size_t i = 0; i + word_shift < NUM_WORDS; ++i)
        {
            res.digits[i] |= (a.digits[i + word_shift] >> bit_shift);
            if (bit_shift > 0 && i + word_shift + 1 < NUM_WORDS)
            {
                res.digits[i] |= (a.digits[i + word_shift + 1] << (64 - bit_shift));
            }
        }
        return res;
    }

    BigInt &operator<<=(size_t shift)
    {
        *this = *this << shift;
        return *this;
    }

    BigInt &operator>>=(size_t shift)
    {
        *this = *this >> shift;
        return *this;
    }

    
    // 6. Các phép toán số học (+, -, *)
    friend BigInt operator+(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        uint64_t carry = 0;
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            unsigned __int128 sum = (unsigned __int128)a.digits[i] + b.digits[i] + carry;
            res.digits[i] = (uint64_t)sum;
            carry = (uint64_t)(sum >> 64);
        }
        return res;
    }

    friend BigInt operator-(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        uint64_t borrow = 0;
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            unsigned __int128 ai = a.digits[i];
            unsigned __int128 bi = (unsigned __int128)b.digits[i] + borrow;
            if (ai < bi)
            {
                res.digits[i] = (uint64_t)((ai + ((unsigned __int128)1 << 64)) - bi);
                borrow = 1;
            }
            else
            {
                res.digits[i] = (uint64_t)(ai - bi);
                borrow = 0;
            }
        }
        return res;
    }

    // Phép nhân thường (tràn bit ở BITS)
    friend BigInt operator*(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            if (a.digits[i] == 0) continue;
            uint64_t carry = 0;
            for (size_t j = 0; i + j < NUM_WORDS; ++j)
            {
                unsigned __int128 cur = (unsigned __int128)a.digits[i] * b.digits[j]
                                      + res.digits[i + j] + carry;
                res.digits[i + j] = (uint64_t)cur;
                carry = (uint64_t)(cur >> 64);
            }
        }
        return res;
    }

    BigInt &operator+=(const BigInt &other)
    {
        *this = *this + other;
        return *this;
    }

    BigInt &operator-=(const BigInt &other)
    {
        *this = *this - other;
        return *this;
    }

    BigInt &operator*=(const BigInt &other)
    {
        *this = *this * other;
        return *this;
    }

    // 7. Các toán tử logic bit (&, |, ^, ~)
    friend BigInt operator&(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i) res.digits[i] = a.digits[i] & b.digits[i];
        return res;
    }

    friend BigInt operator|(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i) res.digits[i] = a.digits[i] | b.digits[i];
        return res;
    }

    friend BigInt operator^(const BigInt &a, const BigInt &b)
    {
        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i) res.digits[i] = a.digits[i] ^ b.digits[i];
        return res;
    }

    BigInt operator~() const
    {
        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i) res.digits[i] = ~digits[i];
        return res;
    }

    BigInt &operator&=(const BigInt &other)
    {
        *this = *this & other;
        return *this;
    }

    BigInt &operator|=(const BigInt &other)
    {
        *this = *this | other;
        return *this;
    }

    BigInt &operator^=(const BigInt &other)
    {
        *this = *this ^ other;
        return *this;
    }

    // 8. Toán tử so sánh (==, !=, <, >, <=, >=)
    friend bool operator==(const BigInt &a, const BigInt &b)
    {
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            if (a.digits[i] != b.digits[i]) return false;
        }
        return true;
    }

    friend bool operator!=(const BigInt &a, const BigInt &b)
    {
        return !(a == b);
    }

    friend bool operator<(const BigInt &a, const BigInt &b)
    {
        for (int i = (int)NUM_WORDS - 1; i >= 0; --i)
        {
            if (a.digits[i] < b.digits[i]) return true;
            if (a.digits[i] > b.digits[i]) return false;
        }
        return false;
    }

    friend bool operator>(const BigInt &a, const BigInt &b)
    {
        return b < a;
    }

    friend bool operator<=(const BigInt &a, const BigInt &b)
    {
        return !(b < a);
    }

    friend bool operator>=(const BigInt &a, const BigInt &b)
    {
        return !(a < b);
    }

    // 9. Phép toán Mô-đun
    /**
     * @brief mod(x, y): Tính x % y bằng thuật toán phục hồi dư theo từng bit.
     */
    static BigInt mod(const BigInt &x, const BigInt &y)
    {
        if (y.is_zero())
        {
            std::cerr << "Loi: Chia cho 0 trong ham mod!" << std::endl;
            return BigInt();
        }
        if (x < y) return x;

        BigInt rem;
        int msb = (int)x.bit_length() - 1;
        if (msb < 0) return rem;

        for (int i = msb; i >= 0; --i)
        {
            bool bit_i = x.get_bit(i);
            bool carry = rem.shift_left_1(bit_i);
            if (carry || rem >= y)
            {
                rem = rem - y;
            }
        }
        return rem;
    }

    /**
     * @brief AddMod(x, y, p): Tính (x + y) % p không lo tràn bit n-bit.
     */
    static BigInt AddMod(const BigInt &x_in, const BigInt &y_in, const BigInt &p)
    {
        BigInt x_tmp, y_tmp;
        const BigInt &x = (x_in >= p) ? (x_tmp = mod(x_in, p)) : x_in;
        const BigInt &y = (y_in >= p) ? (y_tmp = mod(y_in, p)) : y_in;
        BigInt p_minus_y = p - y;
        if (x >= p_minus_y)
        {
            return x - p_minus_y;
        }
        return x + y;
    }

    /**
     * @brief SubMod(x, y, p): Tính (x - y) % p.
     */
    static BigInt SubMod(const BigInt &x_in, const BigInt &y_in, const BigInt &p)
    {
        BigInt x = (x_in >= p) ? mod(x_in, p) : x_in;
        BigInt y = (y_in >= p) ? mod(y_in, p) : y_in;
        if (x >= y)
        {
            return x - y;
        }
        return p - (y - x);
    }

    /**
     * @brief MultMod(x, y, p): Tính (x * y) % p
     */
    static BigInt MultMod(const BigInt &x_in, const BigInt &y_in, const BigInt &p)
    {
        BigInt ret;
        BigInt x = (x_in >= p) ? mod(x_in, p) : x_in;

        int msb = (int)y_in.bit_length() - 1;
        if (msb < 0) return ret;

        for (int i = 0; i <= msb; ++i)
        {
            if (y_in.get_bit(i))
            {
                ret = AddMod(ret, x, p);
            }
            x = AddMod(x, x, p);
        }
        return ret;
    }

    /**
     * @brief Nhân Montgomery: Tính (a * b * R^-1) % p với R = 2^(64 * NUM_WORDS) và p lẻ.
     */
    static BigInt MontMul(const BigInt &a, const BigInt &b, const BigInt &p, uint64_t n_prime)
    {
        uint64_t t[NUM_WORDS + 2] = {0};
        for (size_t i = 0; i < NUM_WORDS; ++i)
        {
            uint64_t carry = 0;
            for (size_t j = 0; j < NUM_WORDS; ++j)
            {
                unsigned __int128 prod = static_cast<unsigned __int128>(a.digits[j]) * b.digits[i] + t[j] + carry;
                t[j] = static_cast<uint64_t>(prod);
                carry = static_cast<uint64_t>(prod >> 64);
            }
            unsigned __int128 sum = static_cast<unsigned __int128>(t[NUM_WORDS]) + carry;
            t[NUM_WORDS] = static_cast<uint64_t>(sum);
            t[NUM_WORDS + 1] = static_cast<uint64_t>(sum >> 64);

            uint64_t m = t[0] * n_prime;
            carry = 0;
            for (size_t j = 0; j < NUM_WORDS; ++j)
            {
                unsigned __int128 prod = static_cast<unsigned __int128>(m) * p.digits[j] + t[j] + carry;
                if (j > 0) t[j - 1] = static_cast<uint64_t>(prod);
                carry = static_cast<uint64_t>(prod >> 64);
            }
            sum = static_cast<unsigned __int128>(t[NUM_WORDS]) + carry;
            t[NUM_WORDS - 1] = static_cast<uint64_t>(sum);
            t[NUM_WORDS] = t[NUM_WORDS + 1] + static_cast<uint64_t>(sum >> 64);
            t[NUM_WORDS + 1] = 0;
        }

        BigInt res;
        for (size_t i = 0; i < NUM_WORDS; ++i) res.digits[i] = t[i];
        if (t[NUM_WORDS] != 0 || res >= p) res = res - p;
        return res;
    }

    /**
     * @brief ExpMod(x, y, p): Tính (x ^ y) % p theo thuật toán Square-and-Multiply
     * kết hợp nhân Montgomery tốc độ cao khi p lẻ.
     */
    static BigInt ExpMod(const BigInt &x_in, const BigInt &y_in, const BigInt &p)
    {
        if (p.is_zero() || p.is_one()) return BigInt();

        int msb = (int)y_in.bit_length() - 1;
        if (msb < 0) return BigInt(1ULL);

        BigInt base = (x_in >= p) ? mod(x_in, p) : x_in;
        if (base.is_zero()) return BigInt();

        if (p.is_odd())
        {
            uint64_t p0 = p.digits[0];
            uint64_t inv = 1;
            for (int i = 0; i < 6; ++i) inv *= 2ULL - p0 * inv;
            uint64_t n_prime = -inv;

            // Chuyển base sang miền Montgomery: base_mont = (base * R) % p
            for (size_t i = 0; i < NUM_WORDS * 64; ++i)
            {
                bool carry = base.shift_left_1();
                if (carry || base >= p) base = base - p;
            }

            BigInt ret = base;
            for (int i = msb - 1; i >= 0; --i)
            {
                ret = MontMul(ret, ret, p, n_prime);
                if (y_in.get_bit(i))
                {
                    ret = MontMul(ret, base, p, n_prime);
                }
            }
            return MontMul(ret, BigInt(1ULL), p, n_prime);
        }

        BigInt ret(1ULL);
        for (int i = 0; i <= msb; ++i)
        {
            if (y_in.get_bit(i))
            {
                ret = MultMod(ret, base, p);
            }
            base = MultMod(base, base, p);
        }
        return ret;
    }

    // 10. Phép chia và phép chia lấy dư (/ và %)
    friend BigInt operator%(const BigInt &a, const BigInt &b)
    {
        return mod(a, b);
    }

    friend BigInt operator/(const BigInt &a, const BigInt &b)
    {
        if (b.is_zero())
        {
            std::cerr << "Loi: Chia cho 0 trong operator/!" << std::endl;
            return BigInt();
        }
        if (a < b) return BigInt();

        BigInt quot;
        BigInt rem;
        int msb = (int)a.bit_length() - 1;
        if (msb < 0) return quot;

        for (int i = msb; i >= 0; --i)
        {
            bool bit_i = a.get_bit(i);
            bool carry = rem.shift_left_1(bit_i);
            if (carry || rem >= b)
            {
                rem = rem - b;
                quot.set_bit(i, true);
            }
        }
        return quot;
    }

    BigInt &operator/=(const BigInt &other)
    {
        *this = *this / other;
        return *this;
    }

    BigInt &operator%=(const BigInt &other)
    {
        *this = *this % other;
        return *this;
    }

    // 11. Chuyển đổi Hex, Thập phân và Byte
    // Xuất chuỗi Hex
    std::string to_hex(bool prefix = true) const
    {
        static constexpr char HEX_CHARS[] = "0123456789abcdef";
        if (is_zero()) return prefix ? "0x0" : "0";
        int top = static_cast<int>(NUM_WORDS) - 1;
        while (top > 0 && digits[top] == 0) top--;

        std::string res = prefix ? "0x" : "";
        uint64_t first = digits[top];
        bool started = false;
        for (int shift = 60; shift >= 0; shift -= 4)
        {
            uint8_t nibble = static_cast<uint8_t>((first >> shift) & 0xF);
            if (nibble != 0 || started)
            {
                res.push_back(HEX_CHARS[nibble]);
                started = true;
            }
        }
        for (int i = top - 1; i >= 0; --i)
        {
            uint64_t w = digits[i];
            for (int shift = 60; shift >= 0; shift -= 4)
            {
                res.push_back(HEX_CHARS[(w >> shift) & 0xF]);
            }
        }
        return res;
    }

    // Xuất chuỗi Thập phân (Decimal)
    std::string to_dec() const
    {
        if (is_zero()) return "0";
        BigInt temp = *this;
        std::string res = "";
        while (!temp.is_zero())
        {
            unsigned __int128 rem = 0;
            for (int i = static_cast<int>(NUM_WORDS) - 1; i >= 0; --i)
            {
                unsigned __int128 cur = (rem << 64) | temp.digits[i];
                temp.digits[i] = static_cast<uint64_t>(cur / 10);
                rem = cur % 10;
            }
            res.push_back(static_cast<char>('0' + static_cast<int>(rem)));
        }
        for (size_t i = 0, j = res.size() - 1; i < j; ++i, --j)
        {
            char tmp = res[i];
            res[i] = res[j];
            res[j] = tmp;
        }
        return res;
    }

    // Khởi tạo từ chuỗi Hex
    static BigInt from_hex(const std::string &hex_str)
    {
        BigInt res;
        std::string s = hex_str;
        if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        {
            s = s.substr(2);
        }
        size_t bit_pos = 0;
        for (int i = (int)s.size() - 1; i >= 0 && bit_pos < BITS; --i)
        {
            char c = s[i];
            uint8_t val = 0;
            if (c >= '0' && c <= '9') val = c - '0';
            else if (c >= 'a' && c <= 'f') val = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') val = c - 'A' + 10;
            else continue;

            size_t word_idx = bit_pos / 64;
            size_t bit_offset = bit_pos % 64;
            res.digits[word_idx] |= ((uint64_t)val) << bit_offset;
            bit_pos += 4;
        }
        return res;
    }

    // Khởi tạo từ chuỗi thập phân
    static BigInt from_dec(const std::string &dec_str)
    {
        BigInt res;
        for (char c : dec_str)
        {
            if (c >= '0' && c <= '9')
            {
                unsigned __int128 carry = c - '0';
                for (size_t i = 0; i < NUM_WORDS; ++i)
                {
                    unsigned __int128 cur = (unsigned __int128)res.digits[i] * 10 + carry;
                    res.digits[i] = (uint64_t)cur;
                    carry = cur >> 64;
                }
            }
        }
        return res;
    }

    // Khởi tạo từ uint64_t
    static BigInt from_u64(uint64_t val)
    {
        return BigInt(val);
    }

    // Nhập từ mảng byte 
    static BigInt from_bytes(const uint8_t *bytes, size_t len, bool big_endian = true)
    {
        BigInt res;
        size_t max_bytes = BITS / 8;
        size_t copy_len = (len < max_bytes) ? len : max_bytes;
        if (big_endian)
        {
            for (size_t i = 0; i < copy_len; ++i)
            {
                size_t byte_idx = copy_len - 1 - i;
                size_t word_idx = i / 8;
                size_t byte_offset = i % 8;
                res.digits[word_idx] |= ((uint64_t)bytes[byte_idx]) << (byte_offset * 8);
            }
        }
        else
        {
            for (size_t i = 0; i < copy_len; ++i)
            {
                size_t word_idx = i / 8;
                size_t byte_offset = i % 8;
                res.digits[word_idx] |= ((uint64_t)bytes[i]) << (byte_offset * 8);
            }
        }
        return res;
    }

    // Xuất ra mảng byte
    void to_bytes(uint8_t *out, size_t len, bool big_endian = true) const
    {
        for (size_t i = 0; i < len; ++i) out[i] = 0;
        size_t max_bytes = BITS / 8;
        size_t copy_len = (len < max_bytes) ? len : max_bytes;
        if (big_endian)
        {
            for (size_t i = 0; i < copy_len; ++i)
            {
                size_t word_idx = i / 8;
                size_t byte_offset = i % 8;
                uint8_t b = (uint8_t)((digits[word_idx] >> (byte_offset * 8)) & 0xFF);
                out[len - 1 - i] = b;
            }
        }
        else
        {
            for (size_t i = 0; i < copy_len; ++i)
            {
                size_t word_idx = i / 8;
                size_t byte_offset = i % 8;
                out[i] = (uint8_t)((digits[word_idx] >> (byte_offset * 8)) & 0xFF);
            }
        }
    }

    // 12. I/O Stream Operators
    friend std::ostream &operator<<(std::ostream &os, const BigInt &val)
    {
        os << val.to_hex();
        return os;
    }

    friend std::istream &operator>>(std::istream &is, BigInt &val)
    {
        std::string s;
        if (is >> s)
        {
            if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
                val = BigInt::from_hex(s);
            else
                val = BigInt::from_dec(s);
        }
        return is;
    }
};


template <size_t BITS>
inline BigInt<BITS> mod(const BigInt<BITS> &x, const BigInt<BITS> &y)
{
    return BigInt<BITS>::mod(x, y);
}

template <size_t BITS>
inline BigInt<BITS> AddMod(const BigInt<BITS> &x, const BigInt<BITS> &y, const BigInt<BITS> &p)
{
    return BigInt<BITS>::AddMod(x, y, p);
}

template <size_t BITS>
inline BigInt<BITS> SubMod(const BigInt<BITS> &x, const BigInt<BITS> &y, const BigInt<BITS> &p)
{
    return BigInt<BITS>::SubMod(x, y, p);
}

template <size_t BITS>
inline BigInt<BITS> MultMod(const BigInt<BITS> &x, const BigInt<BITS> &y, const BigInt<BITS> &p)
{
    return BigInt<BITS>::MultMod(x, y, p);
}

template <size_t BITS>
inline BigInt<BITS> ExpMod(const BigInt<BITS> &x, const BigInt<BITS> &y, const BigInt<BITS> &p)
{
    return BigInt<BITS>::ExpMod(x, y, p);
}

/**
 * @brief Hàm lũy thừa mô-đun (modular_exponentiation) theo yêu cầu Lab 01 - Mục 2.1
 * Tính: (base ^ exponent) % mod
 */
template <size_t BITS>
inline BigInt<BITS> modular_exponentiation(const BigInt<BITS> &base,
                                         const BigInt<BITS> &exponent,
                                         const BigInt<BITS> &mod_val)
{
    return BigInt<BITS>::ExpMod(base, exponent, mod_val);
}

// Kích thước bit mặc định cho kiểu big_int trong Lab 01 (hỗ trợ tối đa 1024 bit)
#ifndef BIGINT_BITS
#define BIGINT_BITS 1024
#endif

// Định nghĩa kiểu big_int theo yêu cầu Lab 01 và các bí danh kích thước bit thông dụng
using big_int    = BigInt<BIGINT_BITS>;

template <size_t BITS>
using UInt = BigInt<BITS>;

using uint128_t  = BigInt<128>;
using uint256_t  = BigInt<256>;
using uint512_t  = BigInt<512>;
using uint1024_t = BigInt<1024>;
using uint2048_t = BigInt<2048>;
using uint4096_t = BigInt<4096>;

#endif // BIGINT_TEMPLATE_H
