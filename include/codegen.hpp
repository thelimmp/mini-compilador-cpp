#ifndef MINIC_CODEGEN_HPP
#define MINIC_CODEGEN_HPP

#include "ast.hpp"

#include <string>

namespace minic {

// Transpila el AST (preferiblemente analizado y optimizado) a código fuente C++17 ejecutable.
std::string emitCpp17(const Program& program);

}  // namespace minic

#endif  // MINIC_CODEGEN_HPP
