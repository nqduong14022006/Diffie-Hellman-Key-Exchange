#include "generate_safe_prime.h"

big_int select_generator(const big_int &p)
{
    big_int one(1);
    big_int two(2);
    big_int q = (p - one) >> 1;

    for (uint64_t candidate = 3; candidate < 100; ++candidate)
    {
        big_int g(candidate);
        if (modular_exponentiation(g, two, p) != one &&
            modular_exponentiation(g, q, p) != one)
        {
            return g;
        }
    }
    return two;
}

big_int generate_private_key(const big_int &p, prng_ctx *ctx = nullptr)
{
    if (!ctx) ctx = get_default_prng();

    big_int two(2);
    if (p <= big_int(4)) return two;

    // Sử dụng bộ sinh số ngẫu nhiên CSPRNG (SHAKE128) để tạo khóa riêng trong khoảng [2, p - 2]
    big_int p_minus_2 = p - two;
    size_t bitsize = p.bit_length();
    big_int private_key = 0;

    do
    {
        private_key = get_random_bigint(ctx, bitsize);
    } while (private_key < two || private_key > p_minus_2);

    return private_key;
}

/**
 * @brief Lựa chọn kích thước bit để sinh ngẫu nhiên Safe Prime p (512-bit hoặc 1024-bit).
 */
int choose_bit_size()
{
    std::cout << "  [1] Sinh ngau nhien Safe Prime p 512-bit  (PRNG + 64 vong MR)\n";
    std::cout << "  [2] Sinh ngau nhien Safe Prime p 1024-bit (PRNG + 64 vong MR)\n";
    std::cout << "Nhap lua chon (1-2, mac dinh = 1): ";

    int choice = 1;
    if (!(std::cin >> choice) || (choice != 1 && choice != 2))
    {
        choice = 1;
    }

    int bit_size = (choice == 2) ? 1024 : 512;
    std::cout << "\n-> Dang sinh ngau nhien Safe Prime p (" << bit_size
              << "-bit) \n\n";
    return bit_size;
}

int main()
{
    // 1. Sinh số nguyên tố lớn p và phần tử sinh g
    int bit_size = choose_bit_size();          // Chọn kích thước 512-bit hoặc 1024-bit
    big_int p = generate_safe_prime(bit_size); // Sinh một số nguyên tố an toàn
    big_int g = select_generator(p);           // Phần tử sinh hợp lệ khác

    std::cout << "So nguyen to an toan p (" << p.bit_length() << " bits):\n" << p << "\n";
    std::cout << "Phan tu sinh g: " << g << "\n\n";

    // 2. Sinh khóa riêng của Alice và Bob
    big_int a = generate_private_key(p); // Khóa riêng của Alice
    big_int b = generate_private_key(p); // Khóa riêng của Bob

    std::cout << "Khoa rieng cua Alice (a): " << a << "\n";
    std::cout << "Khoa rieng cua Bob   (b): " << b << "\n\n";

    // 3. Tính giá trị công khai của Alice và Bob
    big_int A = modular_exponentiation(g, a, p); // Alice tính A = g^a % p
    big_int B = modular_exponentiation(g, b, p); // Bob tính B = g^b % p

    std::cout << "Gia tri cong khai cua Alice (A): " << A << "\n";
    std::cout << "Gia tri cong khai cua Bob   (B): " << B << "\n\n";

    // 4. Tính bí mật chung
    big_int alice_shared_secret = modular_exponentiation(B, a, p); // Alice tính s = B^a % p
    big_int bob_shared_secret = modular_exponentiation(A, b, p);   // Bob tính s = A^b % p

    // 5. Hiển thị kết quả và xác minh rằng bí mật chung trùng khớp
    std::cout << "Bi mat chung Alice nhan duoc: " << alice_shared_secret << "\n";
    std::cout << "Bi mat chung Bob nhan duoc:   " << bob_shared_secret << "\n";
    std::cout << "Qua trinh tinh toan dung khong? " << (alice_shared_secret == bob_shared_secret) << "\n";

    return 0;
}
