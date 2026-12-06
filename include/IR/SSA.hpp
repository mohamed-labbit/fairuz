#ifndef FAIRUZ_IR_SSA_HPP
#define FAIRUZ_IR_SSA_HPP

#include "CFG.hpp"
#include "Parser/ast.hpp"
#include "Support/array.hpp"
#include "Support/string.hpp"
#include "Support/table.hpp"

#include <cassert>
#include <iostream>
#include <optional>
#include <stack>

namespace fairuz {

using ValueId = u64;

struct SSAOperand {
    StringRef name;
    ValueId subscript { 0 };

    SSAOperand() = delete;

    SSAOperand(StringRef n, ValueId sub)
        : name(n)
        , subscript(sub)
    {
    }
};

enum class SSAOperator : int {
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    POW,
    EQ,
    NEQ,
    LT,
    GT,
    LTE,
    GTE,
    BITAND,
    BITOR,
    BITXOR,
    LSHIFT,
    RSHIFT,
    AND,
    OR,
};

struct SSAInstruction {
    enum Kind {
        BINARY,
        UNARY,
        NAME,
    };

    SSAOperand target;
    SSAOperand left;
    std::optional<SSAOperand> right;
    std::optional<AST::ExprKind> op;
    Kind kind;

    SSAInstruction() = delete;

    SSAInstruction(SSAOperand t, SSAOperand l, std::optional<SSAOperand> r, std::optional<AST::ExprKind> op, Kind k)
        : target(t)
        , left(l)
        , right(r)
        , op(op)
        , kind(k)
    {
    }
};

using SSAForm = Array<SSAInstruction>;

class SSAEmitter {
public:
    HashTable<StringRef, ValueId, StringRefHash, StringRefEqual> m_current;

    SSAEmitter() = default;

    std::optional<SSAForm> lower_function(AST::FuncDefStmt const* func)
    {
        assert(func != nullptr);
        if (AST::is_block(func->body)) {
            for (AST::ConstExprPtr p : func->params) {
                if (AST::is_identifier(p))
                    /// seeding function parameters
                    m_current.insert_or_assign(AST::as_identifier(p)->spelling, 0);
            }

            SSAForm ret;
            AST::BlockStmt const* body = AST::as_block(func->body);
            for (AST::ConstStmtPtr p : body->stmts) {
                if (AST::is_expr(p)) {
                    AST::ConstExprPtr expr = AST::as_expr_stmt(p)->expr;
                    if (AST::is_assignment(expr)) {
                        auto instr = lower_assignment(AST::as_assignment_expr(expr));
                        if (!instr) return std::nullopt;
                        ret.push(*instr);
                    }
                }
            }
        }

        return std::nullopt;
    }

    std::optional<SSAForm> lower_function(FunctionCFG const* cfg) {
        
    }

    std::optional<SSAForm> lower_if(FunctionCFG const* cfg) {
        assert(cfg != nullptr);
        
     
    }

    /// lower variables assignment
    std::optional<SSAInstruction> lower_assignment(AST::AssignExpr const* e)
    {
        assert(e != nullptr);

        AST::ConstExprPtr target = e->target;
        AST::ConstExprPtr value = e->value;
        if (!AST::is_identifier(target)) return std::nullopt;
        StringRef const& tar_name = AST::as_identifier(target)->spelling;
        ValueId const tar_id = m_current.contains(tar_name) ? m_current[tar_name] + 1 : 0;

        /// if value is a binary expression
        if (AST::is_binary(value)) {
            AST::BinaryExpr* binary = AST::as_binary(value);
            if (!AST::is_identifier(binary->lhs) || !AST::is_identifier(binary->rhs)) return std::nullopt;

            StringRef const& lhs_name = AST::as_identifier(binary->lhs)->spelling;
            StringRef const& rhs_name = AST::as_identifier(binary->rhs)->spelling;

            ValueId const& lhs_id = m_current.contains(lhs_name) ? m_current[lhs_name] : 0;
            ValueId const& rhs_id = m_current.contains(rhs_name) ? m_current[rhs_name] : 0;

            SSAOperand lhs_op { lhs_name, lhs_id };
            SSAOperand rhs_op { rhs_name, rhs_id };
            SSAOperand tar_op { tar_name, tar_id };

            m_current.insert_or_assign(tar_name, tar_id);
            return SSAInstruction { tar_op, lhs_op, rhs_op, binary->get_kind(), SSAInstruction::Kind::BINARY };
        }

        /// if value is a unary expression
        if (AST::is_unary(value)) {
            AST::UnaryExpr* unary = AST::as_unary(value);
            /// not recursive yet
            if (!AST::is_identifier(unary->operand)) return std::nullopt;

            StringRef const& operand_name = AST::as_identifier(unary->operand)->spelling;
            ValueId const& operand_id = m_current.contains(operand_name) ? m_current[operand_name] : 0;

            SSAOperand operand_op { operand_name, operand_id };
            SSAOperand tar_op { tar_name, tar_id };

            m_current.insert_or_assign(tar_name, tar_id);
            return SSAInstruction { tar_op, operand_op, std::nullopt, unary->get_kind(), SSAInstruction::Kind::UNARY };
        }

        /// if value is a plain identifier
        if (AST::is_identifier(value)) {
            StringRef const& name = AST::as_identifier(value)->spelling;
            ValueId name_id = m_current.contains(name) ? m_current[name] : 0;
            SSAOperand name_op { name, name_id };
            SSAOperand tar_op { tar_name, tar_id };
            m_current.insert_or_assign(tar_name, tar_id);
            return SSAInstruction { tar_op, name_op, std::nullopt, std::nullopt, SSAInstruction::Kind::NAME };
        }

        return std::nullopt;
    }
};

}

#endif // FAIRUZ_IR_SSA_HPP
