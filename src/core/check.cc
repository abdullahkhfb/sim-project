#include "core/check.h"

#include <cstdlib>
#include <iostream>

namespace core {

void Die(const char* message) {
  std::cerr << "fatal: " << message << std::endl;
  std::abort();
}

}  // namespace core
