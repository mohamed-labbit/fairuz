#ifndef FAIRUZ_IR_CFG_HPP
#define FAIRUZ_IR_CFG_HPP

#include "Parser/ast.hpp"
#include "Support/arena.hpp"
#include "Support/array.hpp"

#include <cassert>
#include <cstdint>
#include <utility>
#include <variant>

namespace fairuz {

using BlockId = u64;
inline constexpr BlockId NULL_BLOCK = UINT64_MAX;
inline constexpr BlockId null_block = NULL_BLOCK; // Used by the CFG printer.

struct Jump {
    BlockId target { NULL_BLOCK };
};
struct Branch {
    AST::ConstExprPtr cond { };
    BlockId true_block { NULL_BLOCK };
    BlockId false_block { NULL_BLOCK };
};
struct Return {
    AST::ConstExprPtr value { };
};
using Terminator = std::variant<Jump, Branch, Return>;

struct BasicBlock {
    Array<AST::ConstExprPtr> exprs;
    Terminator term;
};
struct FunctionCFG {
    Array<BasicBlock> blocks;
    BlockId entry { NULL_BLOCK };
    StringRef function_name;
};

class CFGBuilder {
private:
    FunctionCFG* m_current_cfg { nullptr };
    BlockId m_current_block { NULL_BLOCK };
    Array<std::pair<BlockId, BlockId>> m_targets;
    bool m_failed { false };

    BlockId select_block(BlockId id)
    {
        m_current_block = id;
        return id;
    }

    BlockId terminate(Terminator term)
    {
        current_block().term = term;
        return select_block(NULL_BLOCK);
    }

    BlockId fail()
    {
        m_failed = true;
        return select_block(NULL_BLOCK);
    }

public:
    BasicBlock& block(BlockId id)
    {
        assert(m_current_cfg && id < m_current_cfg->blocks.size());
        return m_current_cfg->blocks[id];
    }

    BlockId reserve_block()
    {
        m_current_cfg->blocks.push(BasicBlock { });
        return m_current_cfg->blocks.size() - 1;
    }

    BlockId append_block() { return select_block(reserve_block()); }
    BasicBlock& current_block() { return block(m_current_block); }

    BlockId break_target() const { return m_targets.back().first; }
    BlockId continue_target() const { return m_targets.back().second; }

    BlockId lower_expr(AST::ConstStmtPtr s);
    BlockId lower_block(AST::ConstStmtPtr s);
    BlockId lower_break(AST::ConstStmtPtr);
    BlockId lower_continue(AST::ConstStmtPtr);
    BlockId lower_return(AST::ConstStmtPtr s);
    BlockId lower_while(AST::ConstStmtPtr s);
    BlockId lower_if(AST::ConstStmtPtr s);
    BlockId lower_stmt(AST::ConstStmtPtr stmt);
    // Pass a function with a parsed body. nullptr means this builder could
    // not lower the function; the caller can use the existing compiler path.
    FunctionCFG* build_function_cfg(AST::FuncDefStmt const* func);
};

} // namespace fairuz

#endif
