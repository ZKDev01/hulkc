#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "Lexer.hpp"
#include "parser/Parser.hpp"
#include "codegen/CodeGenerator.hpp"
#include "vm/VM.hpp"
#include "ast/AST.hpp"
#include <sstream>

static std::vector<Token> tokenize(const std::string& source) {
    std::istringstream iss(source);
    Lexer lexer(iss);
    std::vector<Token> tokens;
    Token tok = lexer.getNextToken();
    while (tok.type != TokType::END_OF_FILE) {
        tokens.push_back(tok);
        tok = lexer.getNextToken();
    }
    return tokens;
}

static std::string runHulk(const std::string& source) {
    auto tokens = tokenize(source);
    Parser parser(tokens);
    auto ast = parser.parse();
    REQUIRE(ast != nullptr);

    CodeGenerator gen;
    std::string banner = gen.generate(ast.get());

    BannerParser bp;
    auto prog = bp.parse(banner);

    VM vm;
    vm.load(prog);
    vm.run();

    std::string output;
    for (const auto& line : vm.output()) {
        output += line + "\n";
    }
    return output;
}

TEST_CASE("vm: print number") {
    std::string output = runHulk("print(42)");
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: print string") {
    std::string output = runHulk("print(\"hello\")");
    CHECK(output.find("hello") != std::string::npos);
}

TEST_CASE("vm: arithmetic addition") {
    std::string output = runHulk("print(2 + 3)");
    CHECK(output.find("5") != std::string::npos);
}

TEST_CASE("vm: arithmetic multiplication") {
    std::string output = runHulk("print(4 * 5)");
    CHECK(output.find("20") != std::string::npos);
}

TEST_CASE("vm: precedence") {
    std::string output = runHulk("print(2 + 3 * 4)");
    CHECK(output.find("14") != std::string::npos);
}

TEST_CASE("vm: parentheses") {
    std::string output = runHulk("print((2 + 3) * 4)");
    CHECK(output.find("20") != std::string::npos);
}

TEST_CASE("vm: subtraction") {
    std::string output = runHulk("print(10 - 3)");
    CHECK(output.find("7") != std::string::npos);
}

TEST_CASE("vm: division") {
    std::string output = runHulk("print(10 / 2)");
    CHECK(output.find("5") != std::string::npos);
}

TEST_CASE("vm: modulo") {
    std::string output = runHulk("print(17 % 5)");
    CHECK(output.find("2") != std::string::npos);
}

TEST_CASE("vm: power") {
    std::string output = runHulk("print(2 ^ 3)");
    CHECK(output.find("8") != std::string::npos);
}

TEST_CASE("vm: let variable") {
    std::string output = runHulk("let x = 5 in print(x * 2)");
    CHECK(output.find("10") != std::string::npos);
}

TEST_CASE("vm: if true branch") {
    std::string output = runHulk("if (true) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
    CHECK(output.find("no") == std::string::npos);
}

TEST_CASE("vm: elif true takes first branch") {
    std::string output = runHulk(
        "let x = 0 in if (x == 0) print(\"first\") elif (x == 0) print(\"second\") else print(\"third\")"
    );
    CHECK(output.find("first") != std::string::npos);
    CHECK(output.find("second") == std::string::npos);
    CHECK(output.find("third") == std::string::npos);
}

TEST_CASE("vm: elif takes second branch") {
    std::string output = runHulk(
        "let x = 1 in if (x == 0) print(\"first\") elif (x == 1) print(\"second\") else print(\"third\")"
    );
    CHECK(output.find("first") == std::string::npos);
    CHECK(output.find("second") != std::string::npos);
    CHECK(output.find("third") == std::string::npos);
}

TEST_CASE("vm: elif falls to else") {
    std::string output = runHulk(
        "let x = 99 in if (x == 0) print(\"first\") elif (x == 1) print(\"second\") else print(\"third\")"
    );
    CHECK(output.find("first") == std::string::npos);
    CHECK(output.find("second") == std::string::npos);
    CHECK(output.find("third") != std::string::npos);
}

TEST_CASE("vm: elif inside print argument") {
    std::string output = runHulk(
        "let x = 1 in print(if (x == 0) \"zero\" elif (x == 1) \"one\" else \"other\")"
    );
    CHECK(output.find("one") != std::string::npos);
}

TEST_CASE("vm: multiple elifs") {
    std::string output = runHulk(
        "let x = 2 in "
        "if (x == 0) print(\"zero\") "
        "elif (x == 1) print(\"one\") "
        "elif (x == 2) print(\"two\") "
        "elif (x == 3) print(\"three\") "
        "else print(\"many\")"
    );
    CHECK(output.find("two") != std::string::npos);
}

TEST_CASE("vm: def with block body using elif") {
    std::string output = runHulk(
        "function classify(n) { "
        "  if (n == 0) print(\"zero\") "
        "  elif (n == 1) print(\"one\") "
        "  else print(\"other\"); "
        "}; "
        "classify(1);"
    );
    CHECK(output.find("one") != std::string::npos);
}

TEST_CASE("vm: if false branch") {
    std::string output = runHulk("if (false) print(\"yes\") else print(\"no\")");
    CHECK(output.find("no") != std::string::npos);
    CHECK(output.find("yes") == std::string::npos);
}

TEST_CASE("vm: comparison in if") {
    std::string output = runHulk("if (5 > 3) print(\"greater\"); else print(\"less\")");
    CHECK(output.find("greater") != std::string::npos);
}

TEST_CASE("vm: function call") {
    std::string output = runHulk("function double(x) => x * 2; print(double(21))");
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: function with two params") {
    std::string output = runHulk("function add(a, b) => a + b; print(add(3, 4))");
    CHECK(output.find("7") != std::string::npos);
}

TEST_CASE("vm: block") {
    std::string output = runHulk("{ print(1); print(2); print(3); }");
    CHECK(output.find("1") != std::string::npos);
    CHECK(output.find("2") != std::string::npos);
    CHECK(output.find("3") != std::string::npos);
}

TEST_CASE("vm: assignment") {
    std::string output = runHulk("let x = 5 in { x := 10; print(x); }");
    CHECK(output.find("10") != std::string::npos);
}

TEST_CASE("vm: boolean and") {
    std::string output = runHulk("if (true & true) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: boolean or") {
    std::string output = runHulk("if (false | true) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: boolean not") {
    std::string output = runHulk("if (!false) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: nested let") {
    std::string output = runHulk("let x = 1 in let y = 2 in print(x + y)");
    CHECK(output.find("3") != std::string::npos);
}

TEST_CASE("vm: complex expression") {
    std::string output = runHulk("let a = 2 in let b = 3 in print(a ^ b + 1)");
    CHECK(output.find("9") != std::string::npos);
}

TEST_CASE("vm: equality") {
    std::string output = runHulk("if (5 == 5) print(\"equal\"); else print(\"not equal\")");
    CHECK(output.find("equal") != std::string::npos);
}

TEST_CASE("vm: not equal") {
    std::string output = runHulk("if (5 != 3) print(\"different\"); else print(\"same\")");
    CHECK(output.find("different") != std::string::npos);
}

TEST_CASE("vm: less than or equal") {
    std::string output = runHulk("if (5 <= 5) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: greater than or equal") {
    std::string output = runHulk("if (5 >= 3) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: unary negation") {
    std::string output = runHulk("print(-5 + 10)");
    CHECK(output.find("5") != std::string::npos);
}

TEST_CASE("vm: double negation") {
    std::string output = runHulk("if (!!true) print(\"yes\"); else print(\"no\")");
    CHECK(output.find("yes") != std::string::npos);
}

TEST_CASE("vm: multiple functions") {
    std::string output = runHulk(
        "function f(x) => x + 1; function g(y) => y * 2; print(f(g(3)))"
    );
    CHECK(output.find("7") != std::string::npos);
}

TEST_CASE("vm: multi-var let") {
    std::string output = runHulk("let a = 6, b = a * 7 in print(b)");
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: let inside print") {
    std::string output = runHulk("print(let b = 6 in b * 7)");
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: nested let expression") {
    std::string output = runHulk("print(let a = (let b = 6 in b * 7) in a)");
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: shadowing") {
    std::string output = runHulk(
        "let a = 20 in { let a = 42 in print(a); }"
    );
    CHECK(output.find("42") != std::string::npos);
}

TEST_CASE("vm: boolean variable") {
    std::string output = runHulk(
        "let b = true in if (b) print(\"yes\") else print(\"no\")"
    );
    CHECK(output.find("yes") != std::string::npos);
    CHECK(output.find("no") == std::string::npos);
}

TEST_CASE("vm: string variable") {
    std::string output = runHulk("let s = \"hello\" in print(s)");
    CHECK(output.find("hello") != std::string::npos);
}

TEST_CASE("vm: let with block body") {
    std::string output = runHulk(
        "let a = 5, b = 10, c = 20 in { print(a + b); print(b * c); print(c / a); }"
    );
    CHECK(output.find("15") != std::string::npos);
    CHECK(output.find("200") != std::string::npos);
    CHECK(output.find("4") != std::string::npos);
}

TEST_CASE("vm: recursive factorial") {
    std::string output = runHulk(
        "function fact(x) => if (x == 0) 1 else x * fact(x - 1); print(fact(5));"
    );
    CHECK(output.find("120") != std::string::npos);
}



TEST_CASE("vm: recursive fibonacci") {
    std::string output = runHulk(
        "function fib(n) => if (n == 0) 0 else if (n == 1) 1 else fib(n - 1) + fib(n - 2); print(fib(10));"
    );
    CHECK(output.find("55") != std::string::npos);
}


TEST_CASE("vm: string concat @") {
    std::string output = runHulk(
        "{ print(\"hello\" @ \" world\"); print(\"number: \" @ 42); }"
    );
    CHECK(output.find("hello world") != std::string::npos);
    CHECK(output.find("number: 42") != std::string::npos);
}

TEST_CASE("vm: empty program") {
    std::string output = runHulk("");
    CHECK(output.empty());
}

TEST_CASE("vm: only unused functions") {
    std::string output = runHulk("function foo() => 42");
    CHECK(output.empty());
}

