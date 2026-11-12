// Fatal-error helper. The project does not use exceptions, so violated
// preconditions terminate the program with a message.

#ifndef MODSIM_CORE_CHECK_H_
#define MODSIM_CORE_CHECK_H_

namespace core {

// Prints `message` to stderr and aborts.
[[noreturn]] void Die(const char* message);

}  // namespace core

#endif  // MODSIM_CORE_CHECK_H_
