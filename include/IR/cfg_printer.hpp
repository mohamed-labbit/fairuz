#ifndef FAIRUZ_IR_CFG_PRINTER_HPP
#define FAIRUZ_IR_CFG_PRINTER_HPP

#include "Parser/ast_printer.hpp"
#include "CFG.hpp"

#include <iostream>
#include <variant>

namespace fairuz {

inline void print_cfg(FunctionCFG const& cfg)
{
    auto& out = std::cout;
    out << '\n' << "========= Function Control Flow Graph (" << cfg.function_name << ") =========" << '\n';

    if (cfg.blocks.empty()) {
        out << "CFG (empty)\n";
        return;
    }

    auto print_target = [&](BlockId id) {
        if (id == null_block) out << "<unset>";
        else if (id >= cfg.blocks.size()) out << "<invalid bb" << id << '>';
        else out << "bb" << id;
    };

    AST::ASTPrinter ast(false);
    auto print_expr = [&](AST::ConstExprPtr expr) {
        if (expr) ast.print(expr);
        else out << "<missing expression>\n";
    };

    out << "entry: ";
    print_target(cfg.entry);
    out << '\n';

    // Visit storage order so back edges and self-loops print only once.
    for (u32 i = 0; i < cfg.blocks.size(); ++i) {
        auto const& block = cfg.blocks[i];
        out << "\nbb" << i << ":\n";
        for (auto expr : block.exprs) print_expr(expr);

        if (auto jump = std::get_if<Jump>(&block.term)) {
            out << "  jump -> ";
            print_target(jump->target);
            out << '\n';
        } else if (auto branch = std::get_if<Branch>(&block.term)) {
            out << "  branch on:\n";
            print_expr(branch->cond);
            out << "    true  -> ";
            print_target(branch->true_block);
            out << "\n    false -> ";
            print_target(branch->false_block);
            out << '\n';
        } else {
            auto const& ret = std::get<Return>(block.term);
            if (ret.value) {
                out << "  return value:\n";
                print_expr(ret.value);
            } else {
                out << "  return\n";
            }
        }
    }
}

} // namespace fairuz

#endif // FAIRUZ_IR_CFG_PRINTER_HPP
