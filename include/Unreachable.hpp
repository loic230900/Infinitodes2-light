#ifndef UNREACHABLE_HPP
#define UNREACHABLE_HPP

#include <cassert>
#include <cstdlib>

/// @brief Marqueur d'execution inatteignable (apres un switch exhaustif sur
///        enum class, par exemple). Declenche un assert en debug, abort sinon.
///        L'attribut [[noreturn]] permet au compilateur d'eliminer le warning
///        "control reaches end of non-void function" au site d'appel.
/// @param msg Message decrivant le contexte (utile pour l'assert en debug)
[[noreturn]] inline void unreachable(const char* msg) {
    assert(false && "unreachable");
    (void)msg;
    std::abort();
}

#endif
