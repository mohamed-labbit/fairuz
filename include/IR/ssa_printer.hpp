#ifndef FAIRUZ_IR_SSA_PRINTER_HPP
#define FAIRUZ_IR_SSA_PRINTER_HPP

#include "Parser/ast.hpp"
#include "SSA.hpp"

#include <ostream>
#include <string_view>

namespace fairuz {

inline std::string_view ssa_opcode_name(AST::ExprKind op) noexcept
{
    using K = AST::ExprKind;
    switch (op) {
    case K::OP_ADD: return "add";
    case K::OP_SUB: return "sub";
    case K::OP_MUL: return "mul";
    case K::OP_DIV: return "div";
    case K::OP_MOD: return "mod";
    case K::OP_POW: return "pow";
    case K::OP_EQ: return "eq";
    case K::OP_NEQ: return "ne";
    case K::OP_LT: return "lt";
    case K::OP_GT: return "gt";
    case K::OP_LTE: return "le";
    case K::OP_GTE: return "ge";
    case K::OP_BITAND: return "bitand";
    case K::OP_BITOR: return "bitor";
    case K::OP_BITXOR: return "bitxor";
    case K::OP_LSHIFT: return "shl";
    case K::OP_RSHIFT: return "shr";
    case K::OP_AND: return "and";
    case K::OP_OR: return "or";
    case K::OP_PLUS: return "pos";
    case K::OP_NEG: return "neg";
    case K::OP_BITNOT: return "bitnot";
    case K::OP_NOT: return "not";
    default: return "<invalid-op>";
    }
}

inline std::ostream& operator<<(std::ostream& out, SSAOperand const& operand)
{
    return out << operand.name << '.' << operand.subscript;
}

inline void print_ssa(std::ostream& out, SSAForm const& form)
{
    for (auto const& instruction : form) {
        out << instruction.target << " = " << (instruction.op ? ssa_opcode_name(instruction.op.value()) : "") << ' '
            << instruction.left;
        if (instruction.right) out << ", " << *instruction.right;
        out << '\n';
    }
}

} // namespace fairuz

#endif // FAIRUZ_IR_SSA_PRINTER_HPP
