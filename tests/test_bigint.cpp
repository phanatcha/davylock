#include "../include/bigint.hpp"
#include <cassert>
#include <iostream>

void test_addition();
void test_subtraction();
void test_large_carry();
void test_multiplication();
void test_shifts();
void test_greater_than();

int main() {
  test_addition();
  test_subtraction();
  test_large_carry();
  test_multiplication();
  test_shifts();
  test_greater_than();
  std::cout << "All BigInt foundation tests passed." << std::endl;
  return 0;
}

void test_addition() {
  BigInt a(100);
  BigInt b(100);
  BigInt res = a + b;
  assert(res.to_hex() == "c8");

  BigInt c(-50);
  assert((a + c).to_hex() == "32");
  std::cout << "Addition tests passed!" << std::endl;
}

void test_subtraction() {
  BigInt a(500);
  BigInt b(200);
  assert((a - b).to_hex() == "12c");

  BigInt c(1000);
  BigInt res = b - c;
  assert(res.negative == true);
  assert(res.to_hex() == "-320");
  std::cout << "Subtraction tests passed!" << std::endl;
}

void test_large_carry() {
  BigInt a;
  a.limbs = {0xFFFFFFFF, 0xFFFFFFFF};
  BigInt b(1);
  BigInt res = a + b;
  assert(res.limbs.size() == 3);
  assert(res.limbs[0] == 0);
  assert(res.limbs[1] == 0);
  assert(res.limbs[2] == 1);
  std::cout << "Carry tests passed!" << std::endl;
}

void test_multiplication() {
  BigInt a(0xFFFFFFFF);
  BigInt b(2);
  BigInt res = a * b;
  // 0xFFFFFFFF * 2 = 0x1FFFFFFFE
  assert(res.to_hex() == "1fffffffe");

  BigInt c(-50);
  assert((b * c).to_hex() == "-64");

  BigInt x;
  x.limbs = {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}; // very large
  BigInt y;
  y.limbs = {2};
  BigInt z = x * y;
  // 3 limbs * 2 -> lowest limb = 0xFFFFFFFE, next ones carry
  assert(z.limbs[0] == 0xFFFFFFFE);
  assert(z.limbs[1] == 0xFFFFFFFF);
  assert(z.limbs[2] == 0xFFFFFFFF);
  assert(z.limbs[3] == 1);

  std::cout << "Multiplication tests passed!" << std::endl;
}

void test_shifts() {
  BigInt a(0xFF);
  assert((a << 4).to_hex() == "ff0");
  assert((a << 32).to_hex() == "ff00000000");  // shifts 1 limb
  assert((a << 36).to_hex() == "ff000000000"); // 1 limb + 4 bits

  BigInt b;
  b.limbs = {0x00000000, 0xFF}; // 0xFF00000000
  assert((b >> 32).to_hex() == "ff");
  assert((b >> 4).to_hex() == "ff0000000");

  std::cout << "Shift tests passed!" << std::endl;
}

void test_greater_than() {
  BigInt a(100);
  BigInt b(50);
  BigInt c(-50);
  assert(a > b);
  assert(b > c);
  assert(!(c > a));

  std::cout << "Comparison tests passed!" << std::endl;
}
