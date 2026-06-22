#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "Lexer.hpp"
#include "parser/Parser.hpp"
#include "codegen/CodeGenerator.hpp"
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

static std::string generateBanner(const std::string& source) {
    auto tokens = tokenize(source);
    Parser parser(tokens);
    auto ast = parser.parse();
    REQUIRE(ast != nullptr);
    CodeGenerator gen;
    return gen.generate(ast.get());
}

TEST_CASE("generate: simple number") {
    std::string banner = generateBanner("42");
    CHECK(banner.find(".DATA") != std::string::npos);
    CHECK(banner.find(".CODE") != std::string::npos);
    CHECK(banner.find("function entry") != std::string::npos);
    CHECK(banner.find("RETURN 0") != std::string::npos);
}

TEST_CASE("generate: arithmetic expression") {
    std::string banner = generateBanner("2 + 3");
    CHECK(banner.find("+") != std::string::npos);
}

TEST_CASE("generate: multiplication") {
    std::string banner = generateBanner("4 * 5");
    CHECK(banner.find("*") != std::string::npos);
}

TEST_CASE("generate: precedence preserved") {
    std::string banner = generateBanner("2 + 3 * 4");
    CHECK(banner.find("*") != std::string::npos);
    CHECK(banner.find("+") != std::string::npos);
}

TEST_CASE("generate: print number") {
    std::string banner = generateBanner("print(42)");
    CHECK(banner.find("PRINT") != std::string::npos);
}

TEST_CASE("generate: print string") {
    std::string banner = generateBanner("print(\"hello\")");
    CHECK(banner.find("PRINT") != std::string::npos);
    CHECK(banner.find(".DATA") != std::string::npos);
    CHECK(banner.find("LOAD") != std::string::npos);
}

TEST_CASE("generate: let variable") {
    std::string banner = generateBanner("let x = 5 in x + 1");
    CHECK(banner.find("x =") != std::string::npos);
}

TEST_CASE("generate: if-else") {
    std::string banner = generateBanner("if (true) 1 else 2");
    CHECK(banner.find("IF") != std::string::npos);
    CHECK(banner.find("GOTO") != std::string::npos);
    CHECK(banner.find("LABEL") != std::string::npos);
}

TEST_CASE("generate: elif chain") {
    std::string banner = generateBanner("if (a == 0) 1 elif (a == 1) 2 elif (a == 2) 3 else 4");
    CHECK(banner.find("IF") != std::string::npos);
    CHECK(banner.find("GOTO") != std::string::npos);
    CHECK(banner.find("LABEL") != std::string::npos);
}

TEST_CASE("generate: boolean true") {
    std::string banner = generateBanner("true");
    CHECK(banner.find("= true") != std::string::npos);
}

TEST_CASE("generate: boolean false") {
    std::string banner = generateBanner("false");
    CHECK(banner.find("= false") != std::string::npos);
}

TEST_CASE("generate: comparison") {
    std::string banner = generateBanner("5 > 3");
    CHECK(banner.find(">") != std::string::npos);
}

TEST_CASE("generate: logical and") {
    std::string banner = generateBanner("true & false");
    CHECK(banner.find("&") != std::string::npos);
}

TEST_CASE("generate: logical or") {
    std::string banner = generateBanner("true | false");
    CHECK(banner.find("|") != std::string::npos);
}

TEST_CASE("generate: logical not") {
    std::string banner = generateBanner("!true");
    CHECK(banner.find("!") != std::string::npos);
}

TEST_CASE("generate: unary minus") {
    std::string banner = generateBanner("-5");
    CHECK(banner.find("-") != std::string::npos);
}

TEST_CASE("generate: function definition") {
    std::string banner = generateBanner("function double(x) => x * 2; print(double(5))");
    CHECK(banner.find("function double") != std::string::npos);
    CHECK(banner.find("CALL double") != std::string::npos);
    CHECK(banner.find("RETURN") != std::string::npos);
}

TEST_CASE("generate: block") {
    std::string banner = generateBanner("{ print(1); print(2); }");
    CHECK(banner.find("PRINT") != std::string::npos);
}

TEST_CASE("generate: assignment") {
    std::string banner = generateBanner("let x = 5 in { x := 10; print(x); }");
    CHECK(banner.find("x =") != std::string::npos);
}

TEST_CASE("generate: modulo") {
    std::string banner = generateBanner("17 % 5");
    CHECK(banner.find("%") != std::string::npos);
}

TEST_CASE("generate: power") {
    std::string banner = generateBanner("2 ^ 3");
    CHECK(banner.find("^") != std::string::npos);
}

TEST_CASE("generate: division") {
    std::string banner = generateBanner("10 / 3");
    CHECK(banner.find("/") != std::string::npos);
}

TEST_CASE("generate: not equal") {
    std::string banner = generateBanner("5 != 10");
    CHECK(banner.find("!=") != std::string::npos);
}

TEST_CASE("generate: less than or equal") {
    std::string banner = generateBanner("5 <= 10");
    CHECK(banner.find("<=") != std::string::npos);
}

TEST_CASE("generate: greater than or equal") {
    std::string banner = generateBanner("5 >= 3");
    CHECK(banner.find(">=") != std::string::npos);
}

TEST_CASE("generate: equality") {
    std::string banner = generateBanner("5 == 5");
    CHECK(banner.find("==") != std::string::npos);
}

TEST_CASE("generate: nested if-else") {
    std::string banner = generateBanner("if (true) if (false) 1 else 2 else 3");
    CHECK(banner.find("IF") != std::string::npos);
    CHECK(banner.find("GOTO") != std::string::npos);
}

TEST_CASE("generate: multiple functions") {
    std::string banner = generateBanner(
        "function f(x) => x + 1; function g(y) => y * 2; print(f(g(3)))"
    );
    CHECK(banner.find("function f") != std::string::npos);
    CHECK(banner.find("function g") != std::string::npos);
    CHECK(banner.find("CALL f") != std::string::npos);
    CHECK(banner.find("CALL g") != std::string::npos);
}

TEST_CASE("generate: complex expression") {
    std::string banner = generateBanner("let x = 10 in if (x > 5) print(\"big\") else print(\"small\")");
    CHECK(banner.find("IF") != std::string::npos);
    CHECK(banner.find("PRINT") != std::string::npos);
    CHECK(banner.find("LOAD") != std::string::npos);
}

TEST_CASE("generate: string in data section") {
    std::string banner = generateBanner("print(\"hello world\")");
    CHECK(banner.find("\"hello world\"") != std::string::npos);
}

TEST_CASE("generate: function with multiple params") {
    std::string banner = generateBanner("function add(a, b) => a + b; print(add(3, 4))");
    CHECK(banner.find("function add(a, b)") != std::string::npos);
    CHECK(banner.find("CALL add") != std::string::npos);
}

TEST_CASE("generate: double negation") {
    std::string banner = generateBanner("!!true");
    CHECK(banner.find("!") != std::string::npos);
}

TEST_CASE("generate: subtraction") {
    std::string banner = generateBanner("10 - 5");
    CHECK(banner.find("-") != std::string::npos);
}

TEST_CASE("generate: empty program") {
    std::string banner = generateBanner("");
    CHECK(banner.find(".CODE") != std::string::npos);
    CHECK(banner.find("function entry") != std::string::npos);
    CHECK(banner.find("RETURN 0") != std::string::npos);
}

TEST_CASE("generate: only functions") {
    std::string banner = generateBanner("function foo() => 42");
    CHECK(banner.find(".CODE") != std::string::npos);
    CHECK(banner.find("function entry") != std::string::npos);
    CHECK(banner.find("RETURN 0") != std::string::npos);
    CHECK(banner.find("function foo") != std::string::npos);
}
