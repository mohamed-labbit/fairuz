#include "IR/CFG.hpp"

namespace fairuz {

BlockId CFGBuilder::lower_expr(AST::ConstStmtPtr s)
{
    current_block().exprs.push(AST::as_expr_stmt(s)->expr);
    return m_current_block;
}

BlockId CFGBuilder::lower_block(AST::ConstStmtPtr s)
{
    for (auto stmt : AST::as_block(s)->stmts) {
        if (lower_stmt(stmt) == NULL_BLOCK) break;
    }
    return m_current_block;
}

BlockId CFGBuilder::lower_break(AST::ConstStmtPtr)
{
    if (m_targets.empty()) return fail();
    return terminate(Jump { break_target() });
}

BlockId CFGBuilder::lower_continue(AST::ConstStmtPtr)
{
    if (m_targets.empty()) return fail();
    return terminate(Jump { continue_target() });
}

BlockId CFGBuilder::lower_return(AST::ConstStmtPtr s) { return terminate(Return { AST::as_return(s)->value }); }

BlockId CFGBuilder::lower_while(AST::ConstStmtPtr s)
{
    auto const* loop = AST::as_while(s);
    BlockId const header = reserve_block();
    BlockId const body = reserve_block();
    BlockId const exit = reserve_block();

    terminate(Jump { header });
    block(header).term = Branch { loop->condition, body, exit };

    m_targets.push({ exit, header });
    select_block(body);
    if (lower_stmt(loop->body) != NULL_BLOCK) terminate(Jump { header });
    m_targets.pop();

    return select_block(m_failed ? NULL_BLOCK : exit);
}

BlockId CFGBuilder::lower_if(AST::ConstStmtPtr s)
{
    auto const* cond = AST::as_if(s);
    BlockId const then_entry = reserve_block();
    BlockId const false_target = reserve_block();
    terminate(Branch { cond->condition, then_entry, false_target });

    select_block(then_entry);
    BlockId const then_exit = CFGBuilder::lower_stmt(cond->then_stmt);
    if (m_failed) return NULL_BLOCK;

    if (!cond->else_stmt) {
        if (then_exit != NULL_BLOCK) terminate(Jump { false_target });
        return select_block(false_target);
    }

    select_block(false_target);
    BlockId const else_exit = CFGBuilder::lower_stmt(cond->else_stmt);
    if (m_failed) return NULL_BLOCK;

    // A single surviving arm can receive the following statement directly.
    if (then_exit == NULL_BLOCK) return select_block(else_exit);
    if (else_exit == NULL_BLOCK) return select_block(then_exit);

    BlockId const join = reserve_block();
    block(then_exit).term = Jump { join };
    block(else_exit).term = Jump { join };
    return select_block(join);
}

BlockId CFGBuilder::lower_stmt(AST::ConstStmtPtr stmt)
{
    if (m_current_block == NULL_BLOCK) return NULL_BLOCK;
    using K = AST::Stmt::Kind;
    switch (stmt->get_kind()) {
    case K::BLOCK: return CFGBuilder::lower_block(stmt);
    case K::EXPR: return CFGBuilder::lower_expr(stmt);
    case K::IF: return CFGBuilder::lower_if(stmt);
    case K::WHILE: return CFGBuilder::lower_while(stmt);
    case K::BREAK: return CFGBuilder::lower_break(stmt);
    case K::CONTINUE: return CFGBuilder::lower_continue(stmt);
    case K::RETURN: return CFGBuilder::lower_return(stmt);
    default: return fail();
    }
}

// Pass a function with a parsed body. nullptr means this builder could
// not lower the function; the caller can use the existing compiler path.
FunctionCFG* CFGBuilder::build_function_cfg(AST::FuncDefStmt const* func)
{
    assert(func && func->body && m_targets.empty());
    auto* cfg = get_allocator().allocate_object<FunctionCFG>();
    cfg->function_name = func->name->spelling;
    m_current_cfg = cfg;
    m_failed = false;
    cfg->entry = append_block();

    if (lower_stmt(func->body) != NULL_BLOCK) terminate(Return { nullptr });

    m_current_cfg = nullptr;
    return m_failed ? nullptr : cfg;
}

} // namespace fairuz
