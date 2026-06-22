#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "Lexer.hpp"
#include "parser/Parser.hpp"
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

static bool parseHasErrors(const std::string& source) {
    auto tokens = tokenize(source);
    Parser parser(tokens);
    parser.parse();
    return parser.hasErrors();
}

TEST_CASE("parse simple number") {
    auto ast = parse("42");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->main != nullptr);
    auto* num = dynamic_cast<NumberLiteralNode*>(ast->main.get());
    REQUIRE(num != nullptr);
    CHECK(num->value == 42.0);
}

TEST_CASE("parse float number") {
    auto ast = parse("3.14");
    REQUIRE(ast != nullptr);
    auto* num = dynamic_cast<NumberLiteralNode*>(ast->main.get());
    REQUIRE(num != nullptr);
    CHECK(num->value == doctest::Approx(3.14));
}

TEST_CASE("parse string literal") {
    auto ast = parse("\"hello\"");
    REQUIRE(ast != nullptr);
    auto* str = dynamic_cast<StringLiteralNode*>(ast->main.get());
    REQUIRE(str != nullptr);
    CHECK(str->value == "hello");
}

TEST_CASE("parse boolean true") {
    auto ast = parse("true");
    REQUIRE(ast != nullptr);
    auto* b = dynamic_cast<BoolLiteralNode*>(ast->main.get());
    REQUIRE(b != nullptr);
    CHECK(b->value == true);
}

TEST_CASE("parse boolean false") {
    auto ast = parse("false");
    REQUIRE(ast != nullptr);
    auto* b = dynamic_cast<BoolLiteralNode*>(ast->main.get());
    REQUIRE(b != nullptr);
    CHECK(b->value == false);
}

TEST_CASE("parse variable") {
    auto ast = parse("x");
    REQUIRE(ast != nullptr);
    auto* v = dynamic_cast<VariableNode*>(ast->main.get());
    REQUIRE(v != nullptr);
    CHECK(v->name == "x");
}

TEST_CASE("parse addition") {
    auto ast = parse("2 + 3");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "+");
    auto* left = dynamic_cast<NumberLiteralNode*>(bin->left.get());
    auto* right = dynamic_cast<NumberLiteralNode*>(bin->right.get());
    REQUIRE(left != nullptr);
    REQUIRE(right != nullptr);
    CHECK(left->value == 2.0);
    CHECK(right->value == 3.0);
}

TEST_CASE("parse multiplication") {
    auto ast = parse("4 * 5");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "*");
}

TEST_CASE("parse precedence: multiplication before addition") {
    auto ast = parse("2 + 3 * 4");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "+");

    auto* right = dynamic_cast<BinaryOpNode*>(top->right.get());
    REQUIRE(right != nullptr);
    CHECK(right->op == "*");

    auto* left = dynamic_cast<NumberLiteralNode*>(top->left.get());
    REQUIRE(left != nullptr);
    CHECK(left->value == 2.0);
}

TEST_CASE("parse precedence: parentheses override") {
    auto ast = parse("(2 + 3) * 4");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "*");

    auto* left = dynamic_cast<BinaryOpNode*>(top->left.get());
    REQUIRE(left != nullptr);
    CHECK(left->op == "+");
}

TEST_CASE("parse power right-associative") {
    auto ast = parse("2 ^ 3 ^ 4");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "^");

    auto* right = dynamic_cast<BinaryOpNode*>(top->right.get());
    REQUIRE(right != nullptr);
    CHECK(right->op == "^");
}

TEST_CASE("parse subtraction left-associative") {
    auto ast = parse("10 - 5 - 2");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "-");

    auto* left = dynamic_cast<BinaryOpNode*>(top->left.get());
    REQUIRE(left != nullptr);
    CHECK(left->op == "-");
}

TEST_CASE("parse unary negation") {
    auto ast = parse("-5");
    REQUIRE(ast != nullptr);
    auto* unary = dynamic_cast<UnaryOpNode*>(ast->main.get());
    REQUIRE(unary != nullptr);
    CHECK(unary->op == "-");
    auto* num = dynamic_cast<NumberLiteralNode*>(unary->operand.get());
    REQUIRE(num != nullptr);
    CHECK(num->value == 5.0);
}

TEST_CASE("parse logical not") {
    auto ast = parse("!true");
    REQUIRE(ast != nullptr);
    auto* unary = dynamic_cast<UnaryOpNode*>(ast->main.get());
    REQUIRE(unary != nullptr);
    CHECK(unary->op == "!");
}

TEST_CASE("parse comparison operators") {
    auto ast = parse("5 < 10");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "<");
}

TEST_CASE("parse equality operators") {
    auto ast = parse("a == b");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "==");
}

TEST_CASE("parse logical and") {
    auto ast = parse("true & false");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "&");
}

TEST_CASE("parse logical or") {
    auto ast = parse("true | false");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "|");
}

TEST_CASE("parse let-in") {
    auto ast = parse("let x = 5 in x + 1");
    REQUIRE(ast != nullptr);
    auto* let = dynamic_cast<LetNode*>(ast->main.get());
    REQUIRE(let != nullptr);
    REQUIRE(let->vars.size() == 1);
    CHECK(let->vars[0].name == "x");

    auto* init = dynamic_cast<NumberLiteralNode*>(let->vars[0].init.get());
    REQUIRE(init != nullptr);
    CHECK(init->value == 5.0);

    auto* body = dynamic_cast<BinaryOpNode*>(let->body.get());
    REQUIRE(body != nullptr);
    CHECK(body->op == "+");
}

TEST_CASE("parse let-in with multiple variables") {
    auto ast = parse("let x = 1, y = 2 in x + y");
    REQUIRE(ast != nullptr);
    auto* let = dynamic_cast<LetNode*>(ast->main.get());
    REQUIRE(let != nullptr);
    REQUIRE(let->vars.size() == 2);
    CHECK(let->vars[0].name == "x");
    CHECK(let->vars[1].name == "y");
}

TEST_CASE("parse if-else") {
    auto ast = parse("if (a > b) a else b");
    REQUIRE(ast != nullptr);
    auto* ifNode = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(ifNode != nullptr);

    auto* cond = dynamic_cast<BinaryOpNode*>(ifNode->cond.get());
    REQUIRE(cond != nullptr);
    CHECK(cond->op == ">");

    auto* thenVar = dynamic_cast<VariableNode*>(ifNode->thenExpr.get());
    REQUIRE(thenVar != nullptr);
    CHECK(thenVar->name == "a");

    auto* elseVar = dynamic_cast<VariableNode*>(ifNode->elseExpr.get());
    REQUIRE(elseVar != nullptr);
    CHECK(elseVar->name == "b");
}

TEST_CASE("parse block") {
    auto ast = parse("{ print(1); print(2); }");
    REQUIRE(ast != nullptr);
    auto* block = dynamic_cast<BlockNode*>(ast->main.get());
    REQUIRE(block != nullptr);
    REQUIRE(block->exprs.size() == 2);

    auto* p1 = dynamic_cast<PrintNode*>(block->exprs[0].get());
    REQUIRE(p1 != nullptr);
    auto* p2 = dynamic_cast<PrintNode*>(block->exprs[1].get());
    REQUIRE(p2 != nullptr);
}

TEST_CASE("parse print") {
    auto ast = parse("print(42)");
    REQUIRE(ast != nullptr);
    auto* print = dynamic_cast<PrintNode*>(ast->main.get());
    REQUIRE(print != nullptr);
    auto* num = dynamic_cast<NumberLiteralNode*>(print->expr.get());
    REQUIRE(num != nullptr);
    CHECK(num->value == 42.0);
}

TEST_CASE("parse print with string") {
    auto ast = parse("print(\"hello\")");
    REQUIRE(ast != nullptr);
    auto* print = dynamic_cast<PrintNode*>(ast->main.get());
    REQUIRE(print != nullptr);
    auto* str = dynamic_cast<StringLiteralNode*>(print->expr.get());
    REQUIRE(str != nullptr);
    CHECK(str->value == "hello");
}

TEST_CASE("parse function definition") {
    auto ast = parse("function double(x) => x * 2; print(double(5))");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);

    auto* func = ast->functions[0].get();
    REQUIRE(func != nullptr);
    CHECK(func->name == "double");
    REQUIRE(func->params.size() == 1);
    CHECK(func->params[0].name == "x");

    auto* body = dynamic_cast<BinaryOpNode*>(func->body.get());
    REQUIRE(body != nullptr);
    CHECK(body->op == "*");
}

TEST_CASE("parse function with multiple parameters") {
    auto ast = parse("function add(a, b) => a + b; print(add(3, 4))");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);

    auto* func = ast->functions[0].get();
    REQUIRE(func != nullptr);
    CHECK(func->name == "add");
    REQUIRE(func->params.size() == 2);
    CHECK(func->params[0].name == "a");
    CHECK(func->params[1].name == "b");
}

TEST_CASE("parse assignment") {
    auto ast = parse("let x = 5 in { x := x + 1; print(x); }");
    REQUIRE(ast != nullptr);
    auto* let = dynamic_cast<LetNode*>(ast->main.get());
    REQUIRE(let != nullptr);

    auto* block = dynamic_cast<BlockNode*>(let->body.get());
    REQUIRE(block != nullptr);
    REQUIRE(block->exprs.size() == 2);

    auto* assign = dynamic_cast<AssignmentNode*>(block->exprs[0].get());
    REQUIRE(assign != nullptr);
    CHECK(assign->name == "x");

    auto* rhs = dynamic_cast<BinaryOpNode*>(assign->value.get());
    REQUIRE(rhs != nullptr);
    CHECK(rhs->op == "+");
}

TEST_CASE("parse function call") {
    auto ast = parse("f(1, 2, 3)");
    REQUIRE(ast != nullptr);
    auto* call = dynamic_cast<FunctionCallNode*>(ast->main.get());
    REQUIRE(call != nullptr);
    CHECK(call->name == "f");
    REQUIRE(call->args.size() == 3);

    auto* a1 = dynamic_cast<NumberLiteralNode*>(call->args[0].get());
    auto* a2 = dynamic_cast<NumberLiteralNode*>(call->args[1].get());
    auto* a3 = dynamic_cast<NumberLiteralNode*>(call->args[2].get());
    REQUIRE(a1 != nullptr);
    REQUIRE(a2 != nullptr);
    REQUIRE(a3 != nullptr);
    CHECK(a1->value == 1.0);
    CHECK(a2->value == 2.0);
    CHECK(a3->value == 3.0);
}

TEST_CASE("parse nested if-else") {
    auto ast = parse("if (a) if (b) x else y");
    REQUIRE(ast != nullptr);
    auto* outer = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(outer != nullptr);

    auto* inner = dynamic_cast<IfNode*>(outer->thenExpr.get());
    REQUIRE(inner != nullptr);
    CHECK(inner->thenExpr != nullptr);
    CHECK(inner->elseExpr != nullptr);
}

TEST_CASE("parse complex expression") {
    auto ast = parse("let x = 10 in if (x > 5) print(\"big\") else print(\"small\")");
    REQUIRE(ast != nullptr);
    auto* let = dynamic_cast<LetNode*>(ast->main.get());
    REQUIRE(let != nullptr);

    auto* ifNode = dynamic_cast<IfNode*>(let->body.get());
    REQUIRE(ifNode != nullptr);

    auto* cond = dynamic_cast<BinaryOpNode*>(ifNode->cond.get());
    REQUIRE(cond != nullptr);
    CHECK(cond->op == ">");

    auto* thenPrint = dynamic_cast<PrintNode*>(ifNode->thenExpr.get());
    REQUIRE(thenPrint != nullptr);
}

TEST_CASE("parse modulo operator") {
    auto ast = parse("17 % 5");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "%");
}

TEST_CASE("parse division") {
    auto ast = parse("10 / 3");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "/");
}

TEST_CASE("parse not equal") {
    auto ast = parse("a != b");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "!=");
}

TEST_CASE("parse less than or equal") {
    auto ast = parse("x <= 10");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == "<=");
}

TEST_CASE("parse greater than or equal") {
    auto ast = parse("x >= 10");
    REQUIRE(ast != nullptr);
    auto* bin = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(bin != nullptr);
    CHECK(bin->op == ">=");
}

TEST_CASE("parse multiple functions") {
    auto ast = parse(
        "function f(x) => x + 1;"
        "function g(y) => y * 2;"
        "print(f(g(3)))"
    );
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 2);
    CHECK(ast->functions[0]->name == "f");
    CHECK(ast->functions[1]->name == "g");
}

TEST_CASE("parse precedence: and before or") {
    auto ast = parse("a | b & c");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "|");

    auto* right = dynamic_cast<BinaryOpNode*>(top->right.get());
    REQUIRE(right != nullptr);
    CHECK(right->op == "&");
}

TEST_CASE("parse precedence: comparison before equality") {
    auto ast = parse("a < b == true");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "==");

    auto* left = dynamic_cast<BinaryOpNode*>(top->left.get());
    REQUIRE(left != nullptr);
    CHECK(left->op == "<");
}

TEST_CASE("parse unary with binary") {
    auto ast = parse("-a + b");
    REQUIRE(ast != nullptr);
    auto* top = dynamic_cast<BinaryOpNode*>(ast->main.get());
    REQUIRE(top != nullptr);
    CHECK(top->op == "+");

    auto* left = dynamic_cast<UnaryOpNode*>(top->left.get());
    REQUIRE(left != nullptr);
    CHECK(left->op == "-");
}

TEST_CASE("parse double unary") {
    auto ast = parse("!!true");
    REQUIRE(ast != nullptr);
    auto* outer = dynamic_cast<UnaryOpNode*>(ast->main.get());
    REQUIRE(outer != nullptr);
    CHECK(outer->op == "!");

    auto* inner = dynamic_cast<UnaryOpNode*>(outer->operand.get());
    REQUIRE(inner != nullptr);
    CHECK(inner->op == "!");
}

TEST_CASE("parse empty block") {
    auto ast = parse("{ }");
    REQUIRE(ast != nullptr);
    auto* block = dynamic_cast<BlockNode*>(ast->main.get());
    REQUIRE(block != nullptr);
}

TEST_CASE("parse let with block body") {
    auto ast = parse("let x = 1 in { x := 2; print(x); }");
    REQUIRE(ast != nullptr);
    auto* let = dynamic_cast<LetNode*>(ast->main.get());
    REQUIRE(let != nullptr);
    CHECK(let->vars[0].name == "x");

    auto* block = dynamic_cast<BlockNode*>(let->body.get());
    REQUIRE(block != nullptr);
    REQUIRE(block->exprs.size() == 2);
}

TEST_CASE("parse if without else") {
    auto ast = parse("if (true) print(\"yes\")");
    REQUIRE(ast != nullptr);
    auto* ifNode = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(ifNode != nullptr);
    CHECK(ifNode->elseExpr != nullptr);
}

TEST_CASE("parse elif chain") {
    auto ast = parse("if (a == 0) \"zero\" elif (a == 1) \"one\" else \"other\"");
    REQUIRE(ast != nullptr);
    auto* outer = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(outer != nullptr);

    auto* cond = dynamic_cast<BinaryOpNode*>(outer->cond.get());
    REQUIRE(cond != nullptr);
    CHECK(cond->op == "==");

    auto* thenStr = dynamic_cast<StringLiteralNode*>(outer->thenExpr.get());
    REQUIRE(thenStr != nullptr);
    CHECK(thenStr->value == "zero");

    auto* inner = dynamic_cast<IfNode*>(outer->elseExpr.get());
    REQUIRE(inner != nullptr);

    auto* innerCond = dynamic_cast<BinaryOpNode*>(inner->cond.get());
    REQUIRE(innerCond != nullptr);
    CHECK(innerCond->op == "==");

    auto* innerThen = dynamic_cast<StringLiteralNode*>(inner->thenExpr.get());
    REQUIRE(innerThen != nullptr);
    CHECK(innerThen->value == "one");

    auto* elseStr = dynamic_cast<StringLiteralNode*>(inner->elseExpr.get());
    REQUIRE(elseStr != nullptr);
    CHECK(elseStr->value == "other");
}

TEST_CASE("parse multiple elifs") {
    auto ast = parse("if (x == 0) \"a\" elif (x == 1) \"b\" elif (x == 2) \"c\" else \"d\"");
    REQUIRE(ast != nullptr);
    auto* if1 = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(if1 != nullptr);

    auto* if2 = dynamic_cast<IfNode*>(if1->elseExpr.get());
    REQUIRE(if2 != nullptr);

    auto* if3 = dynamic_cast<IfNode*>(if2->elseExpr.get());
    REQUIRE(if3 != nullptr);

    auto* elseVal = dynamic_cast<StringLiteralNode*>(if3->elseExpr.get());
    REQUIRE(elseVal != nullptr);
    CHECK(elseVal->value == "d");
}

TEST_CASE("parse elif inside function call argument") {
    auto ast = parse("print(if (a > 0) \"pos\" elif (a < 0) \"neg\" else \"zero\")");
    REQUIRE(ast != nullptr);
    auto* print = dynamic_cast<PrintNode*>(ast->main.get());
    REQUIRE(print != nullptr);

    auto* outer = dynamic_cast<IfNode*>(print->expr.get());
    REQUIRE(outer != nullptr);

    auto* inner = dynamic_cast<IfNode*>(outer->elseExpr.get());
    REQUIRE(inner != nullptr);
}

TEST_CASE("parse elif with no space before paren") {
    auto ast = parse("if (true) 1 elif(false) 2 else 3");
    REQUIRE(ast != nullptr);
    auto* outer = dynamic_cast<IfNode*>(ast->main.get());
    REQUIRE(outer != nullptr);

    auto* inner = dynamic_cast<IfNode*>(outer->elseExpr.get());
    REQUIRE(inner != nullptr);
}

TEST_CASE("parse function with block body") {
    auto ast = parse("function f() { print(1); }; print(f())");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);
    CHECK(ast->functions[0]->name == "f");
    auto* block = dynamic_cast<BlockNode*>(ast->functions[0]->body.get());
    REQUIRE(block != nullptr);
}

TEST_CASE("parse function with block body and params") {
    auto ast = parse("function double(x) { print(x * 2); }; print(double(5))");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);
    CHECK(ast->functions[0]->name == "double");
    REQUIRE(ast->functions[0]->params.size() == 1);
    CHECK(ast->functions[0]->params[0].name == "x");
}

TEST_CASE("parse elif inside block function body") {
    auto ast = parse("function test(n) { if (n == 0) \"zero\" elif (n == 1) \"one\" else \"other\"; }; print(test(0))");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);
    CHECK(ast->functions[0]->name == "test");
}

TEST_CASE("parse empty program") {
    auto ast = parse("");
    REQUIRE(ast != nullptr);
    CHECK(ast->functions.empty());
    CHECK(ast->main == nullptr);
}

TEST_CASE("parse only functions") {
    auto ast = parse("function foo() => 42");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);
    CHECK(ast->functions[0]->name == "foo");
    CHECK(ast->main == nullptr);
}

TEST_CASE("parse only types") {
    auto ast = parse("type Point { x = 0; }");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->types.size() == 1);
    CHECK(ast->types[0]->name == "Point");
    CHECK(ast->main == nullptr);
}

TEST_CASE("parse functions and types without main") {
    auto ast = parse("function foo() => 42 type Point { x = 0; }");
    REQUIRE(ast != nullptr);
    REQUIRE(ast->functions.size() == 1);
    REQUIRE(ast->types.size() == 1);
    CHECK(ast->main == nullptr);
}
