#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "Lexer.hpp"
#include "parser/Parser.hpp"
#include "semantic/TypeChecker.hpp"
#include "semantic/TypeInference.hpp"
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

static std::unique_ptr<ProgramNode> parse(const std::string& source) {
    auto tokens = tokenize(source);
    Parser parser(tokens);
    return parser.parse();
}

static bool typeCheck(const std::string& source) {
    auto ast = parse(source);
    if (!ast) return false;
    SymbolTable inferenceSymbols;
    TypeInference inferrer(inferenceSymbols);
    inferrer.infer(ast.get());
    if (inferrer.hasErrors()) return false;
    TypeChecker checker;
    return checker.check(ast.get());
}

static std::vector<std::string> getSemanticErrors(const std::string& source) {
    auto ast = parse(source);
    if (!ast) return {"Parse error"};
    SymbolTable inferenceSymbols;
    TypeInference inferrer(inferenceSymbols);
    inferrer.infer(ast.get());
    if (inferrer.hasErrors()) return inferrer.errors();
    TypeChecker checker;
    checker.check(ast.get());
    return checker.errors();
}

TEST_CASE("valid: simple number") {
    CHECK(typeCheck("42"));
}

TEST_CASE("valid: arithmetic expression") {
    CHECK(typeCheck("2 + 3 * 4"));
}

TEST_CASE("valid: boolean literal") {
    CHECK(typeCheck("true"));
}

TEST_CASE("valid: string literal") {
    CHECK(typeCheck("\"hello\""));
}

TEST_CASE("valid: let with number") {
    CHECK(typeCheck("let x = 5 in x + 1"));
}

TEST_CASE("valid: if with boolean condition") {
    CHECK(typeCheck("if (true) 1 else 2"));
}

TEST_CASE("valid: print number") {
    CHECK(typeCheck("print(42)"));
}

TEST_CASE("valid: print string") {
    CHECK(typeCheck("print(\"hello\")"));
}

TEST_CASE("valid: function definition") {
    CHECK(typeCheck("function double(x) => x * 2; print(double(5))"));
}

TEST_CASE("valid: comparison returns bool") {
    CHECK(typeCheck("if (5 > 3) true else false"));
}

TEST_CASE("valid: logical operators") {
    CHECK(typeCheck("true & false | true"));
}

TEST_CASE("valid: assignment in block") {
    CHECK(typeCheck("let x = 5 in { x := 10; print(x); }"));
}

TEST_CASE("valid: nested let") {
    CHECK(typeCheck("let x = 1 in let y = 2 in x + y"));
}

TEST_CASE("valid: function with multiple params") {
    CHECK(typeCheck("function add(a, b) => a + b; print(add(3, 4))"));
}

TEST_CASE("valid: complex expression") {
    CHECK(typeCheck("let x = 10 in if (x > 5) print(\"big\") else print(\"small\")"));
}

TEST_CASE("error: undefined variable") {
    auto errors = getSemanticErrors("x + 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("no definida") != std::string::npos);
}

TEST_CASE("error: type mismatch in arithmetic") {
    auto errors = getSemanticErrors("5 + true");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Number") != std::string::npos);
}

TEST_CASE("error: if condition not boolean") {
    auto errors = getSemanticErrors("if (5) 1 else 2");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Bool") != std::string::npos);
}

TEST_CASE("ok: print boolean") {
    auto errors = getSemanticErrors("print(true)");
    REQUIRE(errors.empty());
}

TEST_CASE("error: undefined function") {
    auto errors = getSemanticErrors("f(1, 2)");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("no definida") != std::string::npos);
}

TEST_CASE("error: logical operator with numbers") {
    auto errors = getSemanticErrors("5 & 3");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Bool") != std::string::npos);
}

TEST_CASE("error: comparison with bool") {
    auto errors = getSemanticErrors("5 < true");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Number") != std::string::npos);
}

TEST_CASE("error: assignment to undefined variable") {
    auto errors = getSemanticErrors("x := 5");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("no definida") != std::string::npos);
}

TEST_CASE("error: unary not with number") {
    auto errors = getSemanticErrors("!5");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Bool") != std::string::npos);
}

TEST_CASE("error: unary minus with bool") {
    auto errors = getSemanticErrors("-true");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Number") != std::string::npos);
}

TEST_CASE("error: equality with different types") {
    auto errors = getSemanticErrors("5 == true");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("mismo tipo") != std::string::npos);
}

TEST_CASE("valid: equality with same types") {
    CHECK(typeCheck("5 == 10"));
    CHECK(typeCheck("\"a\" == \"b\""));
    CHECK(typeCheck("true == false"));
}

TEST_CASE("valid: modulo operator") {
    CHECK(typeCheck("17 % 5"));
}

TEST_CASE("valid: power operator") {
    CHECK(typeCheck("2 ^ 3"));
}

TEST_CASE("valid: division") {
    CHECK(typeCheck("10 / 3"));
}

TEST_CASE("error: function wrong arity") {
    auto errors = getSemanticErrors("function f(x) => x; f(1, 2)");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("argumentos") != std::string::npos);
}

TEST_CASE("valid: variable shadowing") {
    CHECK(typeCheck("let x = 5 in let x = true in if (x) 1 else 2"));
}

TEST_CASE("valid: block with multiple expressions") {
    CHECK(typeCheck("{ print(1); print(2); print(3); }"));
}

TEST_CASE("valid: let with boolean variable") {
    CHECK(typeCheck("let b = true in if (b) 1 else 0"));
}

TEST_CASE("valid: nested if-else") {
    CHECK(typeCheck("if (true) if (false) 1 else 2 else 3"));
}

TEST_CASE("valid: not equal operator") {
    CHECK(typeCheck("5 != 10"));
}

TEST_CASE("valid: less than or equal") {
    CHECK(typeCheck("5 <= 10"));
}

TEST_CASE("valid: greater than or equal") {
    CHECK(typeCheck("5 >= 3"));
}

TEST_CASE("valid: double negation") {
    CHECK(typeCheck("!!true"));
}

TEST_CASE("valid: negative number in expression") {
    CHECK(typeCheck("-5 + 3"));
}

TEST_CASE("error: mixed types in let") {
    auto errors = getSemanticErrors("let x = 5 in let y = true in x + y");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("Number") != std::string::npos);
}

// ─── Types Tests ──────────────────────────────────────────────

TEST_CASE("valid: simple type definition") {
    CHECK(typeCheck("type Point { x = 0; y = 0; } let p = new Point() in 1"));
}

TEST_CASE("valid: type with constructor args") {
    CHECK(typeCheck("type Point(x, y) { x = x; y = y; } let p = new Point(3, 4) in 1"));
}

TEST_CASE("valid: type with method") {
    CHECK(typeCheck("type Point { x = 0; getX() => self.x; } let p = new Point() in p.getX()"));
}

TEST_CASE("valid: type inheritance") {
    CHECK(typeCheck(
        "type Point { x = 0; y = 0; getX() => self.x; } "
        "type PolarPoint inherits Point { rho() => 1; } "
        "let p = new PolarPoint() in p.getX()"
    ));
}

TEST_CASE("valid: type with annotated attr") {
    CHECK(typeCheck("type Point { x: Number = 0; } let p = new Point() in 1"));
}

TEST_CASE("valid: type with annotated method return") {
    CHECK(typeCheck("type Point { x = 0; getX(): Number => self.x; } let p = new Point() in p.getX()"));
}

TEST_CASE("valid: is expression") {
    CHECK(typeCheck("type A {} let x = new A() in x is A"));
}

TEST_CASE("valid: as expression") {
    CHECK(typeCheck("type A {} let x = new A() in x as A"));
}

TEST_CASE("error: attribute private access from outside") {
    auto errors = getSemanticErrors(
        "type Point { x = 0; } "
        "let p = new Point() in p.x"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("privado") != std::string::npos);
}

TEST_CASE("error: attribute private assign from outside") {
    auto errors = getSemanticErrors(
        "type Point { x = 0; } "
        "let p = new Point() in p.x := 5"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("privado") != std::string::npos);
}

TEST_CASE("error: inherit from Number") {
    auto errors = getSemanticErrors("type MyNum inherits Number { } let x = new MyNum() in 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("built-in") != std::string::npos);
}

TEST_CASE("error: inherit from String") {
    auto errors = getSemanticErrors("type MyStr inherits String { } let x = new MyStr() in 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("built-in") != std::string::npos);
}

TEST_CASE("error: self as assignment target") {
    auto errors = getSemanticErrors(
        "type A { f() => self := 1; } let x = new A() in x.f()"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("self") != std::string::npos);
}

TEST_CASE("error: base as assignment target") {
    auto errors = getSemanticErrors(
        "type A { x = 0; } "
        "type B inherits A { f() => base := 1; } let x = new B() in x.f()"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("base") != std::string::npos);
}

TEST_CASE("error: cyclic inheritance") {
    auto errors = getSemanticErrors(
        "type A inherits B {} "
        "type B inherits A {} "
        "let x = new A() in 1"
    );
    REQUIRE(!errors.empty());
    bool found = errors[0].find("Ciclo") != std::string::npos;
    CHECK(found);
}

TEST_CASE("error: self inheritance") {
    auto errors = getSemanticErrors("type A inherits A {} let x = new A() in 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("heredar de si mismo") != std::string::npos);
}

TEST_CASE("error: self in attribute initializer") {
    auto errors = getSemanticErrors(
        "type A { x = self; } let x = new A() in 1"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("self") != std::string::npos);
}

TEST_CASE("error: base in attribute initializer") {
    auto errors = getSemanticErrors(
        "type Parent { x = 0; } "
        "type Child inherits Parent { y = base; } let x = new Child() in 1"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("base") != std::string::npos);
}

TEST_CASE("error: undefined type for new") {
    auto errors = getSemanticErrors("let x = new UnknownType() in 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("no definido") != std::string::npos);
}

TEST_CASE("error: wrong arg count in new") {
    auto errors = getSemanticErrors("type Point(x, y) { x = x; y = y; } let p = new Point(3) in 1");
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("espera") != std::string::npos);
}

TEST_CASE("valid: accessing own attribute via self inside type") {
    CHECK(typeCheck("type Point { x = 0; getX() => self.x; } let p = new Point() in p.getX()"));
}

TEST_CASE("valid: accessing own attribute by name inside type") {
    CHECK(typeCheck("type Point { x = 0; getX() => x; } let p = new Point() in p.getX()"));
}

TEST_CASE("error: child cannot access parent private attribute via self") {
    auto errors = getSemanticErrors(
        "type Point { x = 0; } "
        "type PolarPoint inherits Point { getX() => self.x; } let p = new PolarPoint() in 1"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("privado") != std::string::npos);
}

TEST_CASE("error: child cannot access parent private attribute by name") {
    auto errors = getSemanticErrors(
        "type Point { x = 0; } "
        "type PolarPoint inherits Point { getX() => x; } let p = new PolarPoint() in 1"
    );
    REQUIRE(!errors.empty());
    CHECK(errors[0].find("no definida") != std::string::npos);
}

TEST_CASE("valid: empty program") {
    CHECK(typeCheck(""));
}

TEST_CASE("valid: only unused functions pass semantic") {
    CHECK(typeCheck("function foo() => 42"));
}

// ─── Type Inference Tests ─────────────────────────────────────

TEST_CASE("inference: param used in arithmetic infers Number") {
    CHECK(typeCheck("function double(x) => x * 2; print(double(5))"));
}

TEST_CASE("inference: param used in addition infers Number") {
    CHECK(typeCheck("function add(a, b) => a + b; print(add(3, 4))"));
}

TEST_CASE("inference: param used in comparison infers Number") {
    CHECK(typeCheck("function isPositive(x) => x > 0; let r = if (isPositive(5)) 1 else 0 in print(r)"));
}

TEST_CASE("inference: param used in subtraction infers Number") {
    CHECK(typeCheck("function fact(x) => let f = 1 in for (i in range(1, x+1)) f := f * i; print(fact(5))"));
}

TEST_CASE("inference: param used in boolean op infers Boolean") {
    CHECK(typeCheck("function negate(b) => !b; let r = if (negate(true)) 1 else 0 in print(r)"));
}

TEST_CASE("inference: param used in logical and infers Boolean") {
    CHECK(typeCheck("function both(a, b) => a & b; let r = if (both(true, false)) 1 else 0 in print(r)"));
}

TEST_CASE("inference: param used in method call") {
    CHECK(typeCheck(
        "type A { f(): Number => 42; } "
        "function callF(x) => x.f(); "
        "let a = new A() in print(callF(a))"
    ));
}

TEST_CASE("inference: multiple params with mixed usage") {
    CHECK(typeCheck("function mix(a, b) => a + b; print(mix(1, 2))"));
}

TEST_CASE("inference: method param used in arithmetic") {
    CHECK(typeCheck(
        "type Calc { "
        "  double(x) => x * 2; "
        "} "
        "let c = new Calc() in print(c.double(5))"
    ));
}

TEST_CASE("inference: param in let body") {
    CHECK(typeCheck("function f(x) => let y = x + 1 in y; print(f(5))"));
}

TEST_CASE("inference: param in if condition") {
    CHECK(typeCheck("function f(x) => if (x > 0) 1 else 0; print(f(5))"));
}

TEST_CASE("inference: let with init from param in arithmetic") {
    CHECK(typeCheck("function f(x) => let y = x * 2 in y; print(f(3))"));
}

TEST_CASE("inference: param passed to another function") {
    CHECK(typeCheck("function double(x) => x * 2; function apply(x) => double(x); print(apply(5))"));
}

TEST_CASE("inference: method param calling another method via type lookup") {
    CHECK(typeCheck(
        "type A { f(): Number => 42; } "
        "function callF(x) => x.f(); "
        "let a = new A() in print(callF(a))"
    ));
}

TEST_CASE("inference: fib function with unannotated params") {
    CHECK(typeCheck(
        "function fib(n) => if (n == 0 | n == 1) 1 else fib(n-1) + fib(n-2); "
        "print(fib(10))"
    ));
}

TEST_CASE("inference: conflicting usage should fail") {
    auto errors = getSemanticErrors(
        "type A {} "
        "function bad(x) => x + 1 @ x;"
    );
    // With @ accepting Number/String/Boolean, @ is no longer inference-conflicting.
    // x + 1 @ x parses as x + (1 @ x) because @ has higher precedence.
    // 1 @ x => String (Number @ Number), then x + String fails.
    CHECK(errors.size() > 0);
    CHECK(errors[0].find("requiere operandos Number") != std::string::npos);
}
