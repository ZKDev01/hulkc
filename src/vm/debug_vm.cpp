#include <iostream>
#include <sstream>
#include "Lexer.hpp"
#include "parser/Parser.hpp"
#include "codegen/CodeGenerator.hpp"
#include "vm/VM.hpp"
#include "ast/AST.hpp"

int main() {
    std::string source = "function f(x) => x; print(f(42))";

    std::istringstream iss(source);
    Lexer lexer(iss);
    std::vector<Token> tokens;
    Token tok = lexer.getNextToken();
    while (tok.type != TokType::END_OF_FILE) {
        tokens.push_back(tok);
        tok = lexer.getNextToken();
    }

    Parser parser(tokens);
    auto ast = parser.parse();

    if (!ast) {
        std::cout << "Parse failed\n";
        return 1;
    }

    CodeGenerator gen;
    std::string banner = gen.generate(ast.get());

    std::cout << "=== BANNER ===\n" << banner << "=== END BANNER ===\n";

    BannerParser bp;
    auto prog = bp.parse(banner);

    std::cout << "Functions: ";
    for (const auto& [name, func] : prog.functions) {
        std::cout << name << "(params=";
        for (auto& p : func.params) std::cout << p << " ";
        std::cout << ", code=" << func.code.size() << ") ";
    }
    std::cout << "\n";

    std::cout << "Entry instructions:\n";
    if (prog.functions.count("entry")) {
        auto& entry = prog.functions["entry"];
        for (size_t i = 0; i < entry.code.size(); i++) {
            auto& instr = entry.code[i];
            std::cout << "  [" << i << "] op=" << (int)instr.op << " dest='" << instr.dest << "' arg1='" << instr.arg1 << "' arg2='" << instr.arg2 << "'\n";
        }
    }

    VM vm;
    vm.load(prog);
    vm.run();

    std::cout << "Output: ";
    for (const auto& line : vm.output()) {
        std::cout << "[" << line << "] ";
    }
    std::cout << "\n";

    return 0;
}
