#pragma once

#include <cstdint>

// The math.cpp file defines these at global scope.
// They are used by net/auth.cpp to produce the SA-MP GPCI key.

int  gen_gpci(char buf[64], unsigned long factor);
void BIG_NUM_MUL(unsigned long in[5], unsigned long out[6], unsigned long factor);