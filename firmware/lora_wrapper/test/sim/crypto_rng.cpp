/* The Crypto library refers to its own generator only for key functions MeshCore does
 * not call. Fail loudly if that changes. */
#include <RNG.h>
#include <stdlib.h>
RNGClass::RNGClass() {}
RNGClass::~RNGClass() {}
void RNGClass::rand(uint8_t*, size_t) { abort(); }
RNGClass RNG;
