#include "../include/bigint.hpp"
#include "../include/modmath.hpp"
#include <cassert>
#include <iostream>

void test_modular_pow();
void test_modulo();

int main() {
  test_modulo();
  test_modular_pow();
  std::cout << "All ModularPow tests passed." << std::endl;
  return 0;
}

void test_modulo() {
  BigInt a(100);
  BigInt b(30);
  std::cout << "a % b = " << (a % b).to_hex() << std::endl;
  assert((a % b).to_hex() == "a"); // 100 % 30 = 10 (0xA)

  BigInt x(0xFFFFFFFF);
  BigInt y(0xFFFF);
  // 0xFFFFFFFF % 0xFFFF = 0, since 0xFFFF * 0x10001 = 0xFFFFFFFF
  assert((x % y).to_hex() == "0");
  std::cout << "Modulo tests passed!" << std::endl;
}

void test_modular_pow() {
  BigInt base(3);
  BigInt exp(10);
  BigInt mod(17);
  BigInt res = modular_pow(base, exp, mod);
  // 3^10 mod 17 = 59049 mod 17 = 8
  assert(res.to_hex() == "8");

  BigInt base2(5);
  BigInt exp2(117);
  BigInt mod2(19);
  // Fermat's Little Theorem: 5^(18) = 1 mod 19
  // 117 = 18 * 6 + 9
  // 5^117 mod 19 = 5^9 mod 19 = 1953125 mod 19
  // 1953125 = 102796 * 19 + 1 -> wait pow(5,9,19) = 1
  BigInt res2 = modular_pow(base2, exp2, mod2);
  assert(res2.to_hex() == "1");

  BigInt base3(2);
  BigInt exp3(255);
  BigInt mod3(257);
  // 2^255 mod 257 = ? 2^8 = 256 = -1 mod 257. (-1)^31 * 2^7 = -1 * 128 = -128 =
  // 129 actually base=2, mod=257. It's a Fermat prime. 2^256 = 1 mod 257. 2^255
  // * 2 = 1 mod 257. Inverse of 2 mod 257 is 129. So 2^255 = 129. 129 = 0x81
  BigInt res3 = modular_pow(base3, exp3, mod3);
  assert(res3.to_hex() == "81");

  std::cout << "Square-and-Multiply tests passed!" << std::endl;
}
