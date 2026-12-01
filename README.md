# Safe Prime Generation & Diffie-Hellman Key Exchange (C++14)

Triển khai hoàn chỉnh hệ thống số nguyên lớn đa độ chính xác, bộ sinh số giả ngẫu nhiên an toàn mật mã (CSPRNG), thuật toán sinh số nguyên tố an toàn (*Safe Prime*) tốc độ cao và giao thức trao đổi khóa **Diffie-Hellman** hoàn toàn bằng chuẩn **C++14 STL** (không phụ thuộc thư viện ngoài).

## Cấu trúc dự án

```text
├── project_01_source/
│   ├── bigint.h                # Template BigInt<BITS> trên Stack, nhân Montgomery CIOS & ExpMod
│   ├── prng.h                  # Bộ sinh CSPRNG dựa trên hàm thấm SHAKE128 (NIST FIPS 202)
│   ├── generate_safe_prime.h   # Sàng kép 168 số nguyên tố nhỏ & kiểm tra Miller-Rabin (64 vòng)
│   └── main.cpp                # Chọn căn nguyên thủy g, sinh khóa riêng & trao đổi khóa Alice-Bob
└── project_01_report/
    └── report.pdf              # Báo cáo kỹ thuật & phân tích toán học chi tiết
```

## Điểm nổi bật kỹ thuật

- **Số học đa độ chính xác (`BigInt<BITS>`):** Lưu trữ mảng từ 64-bit Little-Endian trực tiếp trên Stack (*Zero Heap Allocation*), tích hợp **Nhân mô-đun Montgomery (CIOS)** kết hợp 6 bước lặp **Newton-Raphson**.
- **Sinh Safe Prime tốc độ cao ($p = 2q + 1$):** Căn chỉnh đồng dư $q \equiv 5 \pmod 6$, sàng kép số dư động 32-bit trên 168 số nguyên tố lẻ ($< 1000$) và lọc phân tầng 64 vòng **Miller-Rabin** (sai số $\le 2^{-128}$).
- **CSPRNG & Chống thiên lệch:** Hàm mở rộng đầu ra **SHAKE128** (`keccak_f1600` 24 vòng) khởi tạo hạt giống 256-bit từ `std::random_device`, kết hợp cắt mặt nạ bit và *Rejection Sampling* loại bỏ hoàn toàn *Modulo Bias*.

## Hướng dẫn biên dịch & chạy

Yêu cầu trình biên dịch 64-bit `g++` hoặc `clang++` hỗ trợ chuẩn C++14:

```bash
cd project_01_source
g++ -std=c++14 -Wall -Wextra -O3 main.cpp -o main.exe
./main.exe
```

Để mở rộng kích thước tối đa lên **2048-bit** (hoặc **4096-bit**):

```bash
g++ -std=c++14 -O3 -DBIGINT_BITS=2048 main.cpp -o main_2048.exe
```
