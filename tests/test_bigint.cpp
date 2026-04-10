#include "../include/bigint.hpp"
#include <cassert>
#include <iostream>

void test_addition();
void test_subtraction();
void test_large_carry();

int main()
{
    test_addition();
    test_subtraction();
    test_large_carry();
    std::cout << "All BigInt foundation tests passed." << std::endl;
    return 0;
}

void test_addition()
{
    BigInt a(100);
    BigInt b(100);
    BigInt res = a + b;
    assert(res.to_hex() == "c8");

    BigInt c(-50);
    assert((a + c).to_hex() == "32");
    std::cout << "Addition tests passed!" << std::endl;
}

void test_subtraction()
{
    BigInt a(500);
    BigInt b(200);
    assert((a - b).to_hex() == "12c");

    BigInt c(1000);
    BigInt res = b - c;
    assert(res.negative == true);
    assert(res.to_hex() == "-320");
    std::cout << "Subtraction tests passed!" << std::endl;
}

void test_large_carry()
{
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
