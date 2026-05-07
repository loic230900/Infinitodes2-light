#ifndef UNREACHABLE_HPP
#define UNREACHABLE_HPP

#include <cassert>
#include <cstdlib>

/// @brief Execution inatteignable (ex: apres un switch exhaustif sur enum
///        class). assert en debug, abort sinon. [[noreturn]] elimine le
///        warning "control reaches end of non-void function" au site d'appel.
[[noreturn]] inline void unreachable(const char* msg) {
    assert(false && "unreachable");
    (void)msg;
    std::abort();
}

#endif
