#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "Lexer.hpp"
#include <sstream>
#include <fstream>

static std::vector<Token> tokenize(const std::string& source) {
    std::istringstream iss(source);
    Lexer lexer(iss);
    std::vector<Token> tokens;
    Token tok = lexer.getNextToken();
    while (tok.type != TokType::END_OF_FILE) {
        tokens.push_back(tok);
        tok = lexer.getNextToken();
    }
    tokens.push_back(tok);
    return tokens;
}

static void checkTokens(const std::string& source,
                        const std::vector<TokType>& expected) {
    auto tokens = tokenize(source);
    REQUIRE(tokens.size() == expected.size());
    for (size_t i = 0; i < tokens.size(); ++i) {
        INFO("Token " << i << ": expected "
             << Token(TokType::END_OF_FILE, "", 0, 0).typeToString() // just to compare
             << " but got something else");
        CHECK(tokens[i].type == expected[i]);
    }
}

static std::string typeName(TokType t) {
    return Token(t, "", 0, 0).typeToString();
}

TEST_CASE("empty input") {
    auto tokens = tokenize("");
    REQUIRE(tokens.size() == 1);
    CHECK(tokens[0].type == TokType::END_OF_FILE);
}

TEST_CASE("numbers") {
    auto tokens = tokenize("42");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::NUMBER);
    CHECK(tokens[0].lexeme == "42");
    CHECK(tokens[1].type == TokType::END_OF_FILE);

    tokens = tokenize("3.1416");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::NUMBER);
    CHECK(tokens[0].lexeme == "3.1416");
}

TEST_CASE("identifiers") {
    auto tokens = tokenize("x foo bar_1");
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokType::IDENTIFIER);
    CHECK(tokens[0].lexeme == "x");
    CHECK(tokens[1].type == TokType::IDENTIFIER);
    CHECK(tokens[1].lexeme == "foo");
    CHECK(tokens[2].type == TokType::IDENTIFIER);
    CHECK(tokens[2].lexeme == "bar_1");
    CHECK(tokens[3].type == TokType::END_OF_FILE);
}

TEST_CASE("keywords") {
    auto tokens = tokenize("let function if else while for true false type");
    REQUIRE(tokens.size() == 10);
    CHECK(tokens[0].type == TokType::KW_LET);
    CHECK(tokens[1].type == TokType::KW_FUNCTION);
    CHECK(tokens[2].type == TokType::KW_IF);
    CHECK(tokens[3].type == TokType::KW_ELSE);
    CHECK(tokens[4].type == TokType::KW_WHILE);
    CHECK(tokens[5].type == TokType::KW_FOR);
    CHECK(tokens[6].type == TokType::KW_TRUE);
    CHECK(tokens[7].type == TokType::KW_FALSE);
    CHECK(tokens[8].type == TokType::KW_TYPE);
    CHECK(tokens[9].type == TokType::END_OF_FILE);
}

TEST_CASE("print and sin are identifiers, not keywords") {
    auto tokens = tokenize("print sin cos tan log PI");
    REQUIRE(tokens.size() == 7);
    for (size_t i = 0; i < 6; ++i) {
        CHECK(tokens[i].type == TokType::IDENTIFIER);
    }
    CHECK(tokens[6].type == TokType::END_OF_FILE);
}

TEST_CASE("string literal") {
    auto tokens = tokenize("\"Hello\"");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::STRING);
    CHECK(tokens[0].lexeme == "Hello");
}

TEST_CASE("string with escapes") {
    auto tokens = tokenize("\"hello\\nworld\"");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::STRING);
    CHECK(tokens[0].lexeme == "hello\nworld");

    tokens = tokenize("\"tab\\there\"");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::STRING);
    CHECK(tokens[0].lexeme == "tab\there");

    tokens = tokenize("\"quote\\\"inside\"");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::STRING);
    CHECK(tokens[0].lexeme == "quote\"inside");
}

TEST_CASE("unterminated string") {
    auto tokens = tokenize("\"unclosed");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::TOKEN_ERROR);
    CHECK(tokens[1].type == TokType::END_OF_FILE);
}

TEST_CASE("single character operators") {
    auto tokens = tokenize("+-*/^&|!.@");
    REQUIRE(tokens.size() == 11);
    CHECK(tokens[0].type == TokType::PLUS);
    CHECK(tokens[1].type == TokType::MINUS);
    CHECK(tokens[2].type == TokType::STAR);
    CHECK(tokens[3].type == TokType::SLASH);
    CHECK(tokens[4].type == TokType::CARET);
    CHECK(tokens[5].type == TokType::AND);
    CHECK(tokens[6].type == TokType::OR);
    CHECK(tokens[7].type == TokType::NOT);
    CHECK(tokens[8].type == TokType::DOT);
    CHECK(tokens[9].type == TokType::AT);
    CHECK(tokens[10].type == TokType::END_OF_FILE);
}

TEST_CASE("two character operators") {
    auto tokens = tokenize(":= <= >= == != @@ => ->");
    REQUIRE(tokens.size() == 9);
    CHECK(tokens[0].type == TokType::ASSIGN);
    CHECK(tokens[0].lexeme == ":=");
    CHECK(tokens[1].type == TokType::LE);
    CHECK(tokens[1].lexeme == "<=");
    CHECK(tokens[2].type == TokType::GE);
    CHECK(tokens[2].lexeme == ">=");
    CHECK(tokens[3].type == TokType::EQ);
    CHECK(tokens[3].lexeme == "==");
    CHECK(tokens[4].type == TokType::NE);
    CHECK(tokens[4].lexeme == "!=");
    CHECK(tokens[5].type == TokType::ATAT);
    CHECK(tokens[5].lexeme == "@@");
    CHECK(tokens[6].type == TokType::DARROW);
    CHECK(tokens[6].lexeme == "=>");
    CHECK(tokens[7].type == TokType::ARROW);
    CHECK(tokens[7].lexeme == "->");
    CHECK(tokens[8].type == TokType::END_OF_FILE);

    tokens = tokenize("->");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::ARROW);
    CHECK(tokens[0].lexeme == "->");
}

TEST_CASE("single char: = and : without pair") {
    auto tokens = tokenize("= : < > ! @ -");
    REQUIRE(tokens.size() == 8);
    CHECK(tokens[0].type == TokType::EQUAL);
    CHECK(tokens[0].lexeme == "=");
    CHECK(tokens[1].type == TokType::COLON);
    CHECK(tokens[1].lexeme == ":");
    CHECK(tokens[2].type == TokType::LESS);
    CHECK(tokens[3].type == TokType::GREATER);
    CHECK(tokens[4].type == TokType::NOT);
    CHECK(tokens[5].type == TokType::AT);
    CHECK(tokens[6].type == TokType::MINUS);
}

TEST_CASE("punctuation") {
    auto tokens = tokenize("(){}[];,.");
    REQUIRE(tokens.size() == 10);
    CHECK(tokens[0].type == TokType::LPAREN);
    CHECK(tokens[1].type == TokType::RPAREN);
    CHECK(tokens[2].type == TokType::LBRACE);
    CHECK(tokens[3].type == TokType::RBRACE);
    CHECK(tokens[4].type == TokType::LBRACKET);
    CHECK(tokens[5].type == TokType::RBRACKET);
    CHECK(tokens[6].type == TokType::SEMICOLON);
    CHECK(tokens[7].type == TokType::COMMA);
    CHECK(tokens[8].type == TokType::DOT);
    CHECK(tokens[9].type == TokType::END_OF_FILE);
}

TEST_CASE("line comment") {
    auto tokens = tokenize("// comment\n42");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::NUMBER);
    CHECK(tokens[0].lexeme == "42");
    CHECK(tokens[0].line == 2);
}

TEST_CASE("block comment") {
    auto tokens = tokenize("/* block */42");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::NUMBER);
    CHECK(tokens[0].lexeme == "42");
}

TEST_CASE("block comment multiline") {
    auto tokens = tokenize("/* line1\nline2 */42");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::NUMBER);
    CHECK(tokens[0].lexeme == "42");
}

TEST_CASE("invalid character") {
    auto tokens = tokenize("#");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::TOKEN_ERROR);
    CHECK(tokens[0].lexeme == "#");
}

TEST_CASE("number then letter error") {
    auto tokens = tokenize("42abc");
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].type == TokType::TOKEN_ERROR);
    CHECK(tokens[0].lexeme == "42a");
    CHECK(tokens[1].type == TokType::IDENTIFIER);
    CHECK(tokens[1].lexeme == "bc");
    CHECK(tokens[2].type == TokType::END_OF_FILE);
}

TEST_CASE("complex expression") {
    auto tokens = tokenize("let x = 5 in x + 1");
    REQUIRE(tokens.size() == 9);
    CHECK(tokens[0].type == TokType::KW_LET);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "x");
    CHECK(tokens[2].type == TokType::EQUAL);
    CHECK(tokens[3].type == TokType::NUMBER);      CHECK(tokens[3].lexeme == "5");
    CHECK(tokens[4].type == TokType::KW_IN);
    CHECK(tokens[5].type == TokType::IDENTIFIER);  CHECK(tokens[5].lexeme == "x");
    CHECK(tokens[6].type == TokType::PLUS);
    CHECK(tokens[7].type == TokType::NUMBER);      CHECK(tokens[7].lexeme == "1");
    CHECK(tokens[8].type == TokType::END_OF_FILE);
}

TEST_CASE("function definition with darrow") {
    auto tokens = tokenize("function f(x) => x + 1;");
    REQUIRE(tokens.size() == 11);
    CHECK(tokens[0].type == TokType::KW_FUNCTION);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "f");
    CHECK(tokens[2].type == TokType::LPAREN);
    CHECK(tokens[3].type == TokType::IDENTIFIER);  CHECK(tokens[3].lexeme == "x");
    CHECK(tokens[4].type == TokType::RPAREN);
    CHECK(tokens[5].type == TokType::DARROW);
    CHECK(tokens[6].type == TokType::IDENTIFIER);  CHECK(tokens[6].lexeme == "x");
    CHECK(tokens[7].type == TokType::PLUS);
    CHECK(tokens[8].type == TokType::NUMBER);      CHECK(tokens[8].lexeme == "1");
    CHECK(tokens[9].type == TokType::SEMICOLON);
    CHECK(tokens[10].type == TokType::END_OF_FILE);
}

TEST_CASE("type definition") {
    auto tokens = tokenize("type Point(x, y) { x = x; }");
    REQUIRE(tokens.size() == 14);
    CHECK(tokens[0].type == TokType::KW_TYPE);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "Point");
    CHECK(tokens[2].type == TokType::LPAREN);
    CHECK(tokens[3].type == TokType::IDENTIFIER);  CHECK(tokens[3].lexeme == "x");
    CHECK(tokens[4].type == TokType::COMMA);
    CHECK(tokens[5].type == TokType::IDENTIFIER);  CHECK(tokens[5].lexeme == "y");
    CHECK(tokens[6].type == TokType::RPAREN);
    CHECK(tokens[7].type == TokType::LBRACE);
    CHECK(tokens[8].type == TokType::IDENTIFIER);  CHECK(tokens[8].lexeme == "x");
    CHECK(tokens[9].type == TokType::EQUAL);
    CHECK(tokens[10].type == TokType::IDENTIFIER); CHECK(tokens[10].lexeme == "x");
    CHECK(tokens[11].type == TokType::SEMICOLON);
    CHECK(tokens[12].type == TokType::RBRACE);
    CHECK(tokens[13].type == TokType::END_OF_FILE);
}

TEST_CASE("let-in with assignment") {
    auto tokens = tokenize("a := 10");
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokType::IDENTIFIER);  CHECK(tokens[0].lexeme == "a");
    CHECK(tokens[1].type == TokType::ASSIGN);
    CHECK(tokens[1].lexeme == ":=");
    CHECK(tokens[2].type == TokType::NUMBER);      CHECK(tokens[2].lexeme == "10");
    CHECK(tokens[3].type == TokType::END_OF_FILE);
}

TEST_CASE("if condition") {
    auto tokens = tokenize("if (a < b) print(\"ok\");");
    REQUIRE(tokens.size() == 12);
    CHECK(tokens[0].type == TokType::KW_IF);
    CHECK(tokens[1].type == TokType::LPAREN);
    CHECK(tokens[2].type == TokType::IDENTIFIER);  CHECK(tokens[2].lexeme == "a");
    CHECK(tokens[3].type == TokType::LESS);
    CHECK(tokens[4].type == TokType::IDENTIFIER);  CHECK(tokens[4].lexeme == "b");
    CHECK(tokens[5].type == TokType::RPAREN);
    CHECK(tokens[6].type == TokType::IDENTIFIER);  CHECK(tokens[6].lexeme == "print");
    CHECK(tokens[7].type == TokType::LPAREN);
    CHECK(tokens[8].type == TokType::STRING);      CHECK(tokens[8].lexeme == "ok");
    CHECK(tokens[9].type == TokType::RPAREN);
    CHECK(tokens[10].type == TokType::SEMICOLON);
    CHECK(tokens[11].type == TokType::END_OF_FILE);
}

TEST_CASE("line column tracking") {
    auto tokens = tokenize("a\nb");
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].type == TokType::IDENTIFIER);
    CHECK(tokens[0].lexeme == "a");
    CHECK(tokens[0].line == 1);
    CHECK(tokens[0].column == 1);
    CHECK(tokens[1].type == TokType::IDENTIFIER);
    CHECK(tokens[1].lexeme == "b");
    CHECK(tokens[1].line == 2);
    CHECK(tokens[1].column == 1);
    CHECK(tokens[2].type == TokType::END_OF_FILE);
}

TEST_CASE("elif and else keywords") {
    auto tokens = tokenize("if a elif b else c");
    REQUIRE(tokens.size() == 7);
    CHECK(tokens[0].type == TokType::KW_IF);
    CHECK(tokens[1].type == TokType::IDENTIFIER);
    CHECK(tokens[2].type == TokType::KW_ELIF);
    CHECK(tokens[3].type == TokType::IDENTIFIER);
    CHECK(tokens[4].type == TokType::KW_ELSE);
    CHECK(tokens[5].type == TokType::IDENTIFIER);
    CHECK(tokens[6].type == TokType::END_OF_FILE);
}

TEST_CASE("inherits and new and self and base") {
    auto tokens = tokenize("inherits new self base");
    REQUIRE(tokens.size() == 5);
    CHECK(tokens[0].type == TokType::KW_INHERITS);
    CHECK(tokens[1].type == TokType::KW_NEW);
    CHECK(tokens[2].type == TokType::KW_SELF);
    CHECK(tokens[3].type == TokType::KW_BASE);
    CHECK(tokens[4].type == TokType::END_OF_FILE);
}

TEST_CASE("protocol and def keywords") {
    auto tokens = tokenize("protocol def");
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].type == TokType::KW_PROTOCOL);
    CHECK(tokens[1].type == TokType::KW_DEF);
    CHECK(tokens[2].type == TokType::END_OF_FILE);
}

TEST_CASE("modulo operator") {
    auto tokens = tokenize("a % b");
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokType::IDENTIFIER); CHECK(tokens[0].lexeme == "a");
    CHECK(tokens[1].type == TokType::MOD);        CHECK(tokens[1].lexeme == "%");
    CHECK(tokens[2].type == TokType::IDENTIFIER); CHECK(tokens[2].lexeme == "b");
    CHECK(tokens[3].type == TokType::END_OF_FILE);
}

TEST_CASE("modulo in arithmetic expression") {
    auto tokens = tokenize("42 % 2 == 0");
    REQUIRE(tokens.size() == 6);
    CHECK(tokens[0].type == TokType::NUMBER);  CHECK(tokens[0].lexeme == "42");
    CHECK(tokens[1].type == TokType::MOD);     CHECK(tokens[1].lexeme == "%");
    CHECK(tokens[2].type == TokType::NUMBER);  CHECK(tokens[2].lexeme == "2");
    CHECK(tokens[3].type == TokType::EQ);      CHECK(tokens[3].lexeme == "==");
    CHECK(tokens[4].type == TokType::NUMBER);  CHECK(tokens[4].lexeme == "0");
    CHECK(tokens[5].type == TokType::END_OF_FILE);
}

TEST_CASE("is keyword for type checking") {
    auto tokens = tokenize("x is Bird");
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokType::IDENTIFIER);   CHECK(tokens[0].lexeme == "x");
    CHECK(tokens[1].type == TokType::KW_IS);
    CHECK(tokens[2].type == TokType::IDENTIFIER);   CHECK(tokens[2].lexeme == "Bird");
    CHECK(tokens[3].type == TokType::END_OF_FILE);
}

TEST_CASE("as keyword for downcasting") {
    auto tokens = tokenize("x as B");
    REQUIRE(tokens.size() == 4);
    CHECK(tokens[0].type == TokType::IDENTIFIER);   CHECK(tokens[0].lexeme == "x");
    CHECK(tokens[1].type == TokType::KW_AS);
    CHECK(tokens[2].type == TokType::IDENTIFIER);   CHECK(tokens[2].lexeme == "B");
    CHECK(tokens[3].type == TokType::END_OF_FILE);
}

TEST_CASE("extends keyword for protocols") {
    auto tokens = tokenize("protocol Equatable extends Hashable");
    REQUIRE(tokens.size() == 5);
    CHECK(tokens[0].type == TokType::KW_PROTOCOL);
    CHECK(tokens[1].type == TokType::IDENTIFIER);   CHECK(tokens[1].lexeme == "Equatable");
    CHECK(tokens[2].type == TokType::KW_EXTENDS);
    CHECK(tokens[3].type == TokType::IDENTIFIER);   CHECK(tokens[3].lexeme == "Hashable");
    CHECK(tokens[4].type == TokType::END_OF_FILE);
}

TEST_CASE("is and as are keywords not identifiers") {
    auto tokens = tokenize("is as");
    REQUIRE(tokens.size() == 3);
    CHECK(tokens[0].type == TokType::KW_IS);
    CHECK(tokens[1].type == TokType::KW_AS);
    CHECK(tokens[2].type == TokType::END_OF_FILE);
}

TEST_CASE("extends is keyword not identifier") {
    auto tokens = tokenize("extends");
    REQUIRE(tokens.size() == 2);
    CHECK(tokens[0].type == TokType::KW_EXTENDS);
    CHECK(tokens[1].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: type check with is in if-elif-else") {
    auto tokens = tokenize("if (x is Bird) \"bird\" elif (x is Plane) \"plane\" else \"Superman\"");
    REQUIRE(tokens.size() == 17);
    CHECK(tokens[0].type == TokType::KW_IF);
    CHECK(tokens[1].type == TokType::LPAREN);
    CHECK(tokens[2].type == TokType::IDENTIFIER);  CHECK(tokens[2].lexeme == "x");
    CHECK(tokens[3].type == TokType::KW_IS);
    CHECK(tokens[4].type == TokType::IDENTIFIER);  CHECK(tokens[4].lexeme == "Bird");
    CHECK(tokens[5].type == TokType::RPAREN);
    CHECK(tokens[6].type == TokType::STRING);      CHECK(tokens[6].lexeme == "bird");
    CHECK(tokens[7].type == TokType::KW_ELIF);
    CHECK(tokens[8].type == TokType::LPAREN);
    CHECK(tokens[9].type == TokType::IDENTIFIER);  CHECK(tokens[9].lexeme == "x");
    CHECK(tokens[10].type == TokType::KW_IS);
    CHECK(tokens[11].type == TokType::IDENTIFIER); CHECK(tokens[11].lexeme == "Plane");
    CHECK(tokens[12].type == TokType::RPAREN);
    CHECK(tokens[13].type == TokType::STRING);     CHECK(tokens[13].lexeme == "plane");
    CHECK(tokens[14].type == TokType::KW_ELSE);
    CHECK(tokens[15].type == TokType::STRING);     CHECK(tokens[15].lexeme == "Superman");
    CHECK(tokens[16].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: downcast with as") {
    auto tokens = tokenize("let y : B = x as B");
    REQUIRE(tokens.size() == 9);
    CHECK(tokens[0].type == TokType::KW_LET);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "y");
    CHECK(tokens[2].type == TokType::COLON);
    CHECK(tokens[3].type == TokType::IDENTIFIER);  CHECK(tokens[3].lexeme == "B");
    CHECK(tokens[4].type == TokType::EQUAL);
    CHECK(tokens[5].type == TokType::IDENTIFIER);  CHECK(tokens[5].lexeme == "x");
    CHECK(tokens[6].type == TokType::KW_AS);
    CHECK(tokens[7].type == TokType::IDENTIFIER);  CHECK(tokens[7].lexeme == "B");
    CHECK(tokens[8].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: protocol extends protocol") {
    auto tokens = tokenize("protocol Equatable extends Hashable { equals(other: Object): Boolean; }");
    REQUIRE(tokens.size() == 16);
    CHECK(tokens[0].type == TokType::KW_PROTOCOL);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "Equatable");
    CHECK(tokens[2].type == TokType::KW_EXTENDS);
    CHECK(tokens[3].type == TokType::IDENTIFIER);  CHECK(tokens[3].lexeme == "Hashable");
    CHECK(tokens[4].type == TokType::LBRACE);
    CHECK(tokens[5].type == TokType::IDENTIFIER);  CHECK(tokens[5].lexeme == "equals");
    CHECK(tokens[6].type == TokType::LPAREN);
    CHECK(tokens[7].type == TokType::IDENTIFIER);  CHECK(tokens[7].lexeme == "other");
    CHECK(tokens[8].type == TokType::COLON);
    CHECK(tokens[9].type == TokType::IDENTIFIER);  CHECK(tokens[9].lexeme == "Object");
    CHECK(tokens[10].type == TokType::RPAREN);
    CHECK(tokens[11].type == TokType::COLON);
    CHECK(tokens[12].type == TokType::IDENTIFIER); CHECK(tokens[12].lexeme == "Boolean");
    CHECK(tokens[13].type == TokType::SEMICOLON);
    CHECK(tokens[14].type == TokType::RBRACE);
    CHECK(tokens[15].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: complete type checking example") {
    auto tokens = tokenize(
        "type Bird { }\n"
        "type Plane { }\n"
        "type Superman { }\n"
        "let x = new Superman() in\n"
        "    if (x is Bird) print(\"bird\")\n"
        "    elif (x is Plane) print(\"plane\")\n"
        "    else print(\"Superman\");"
    );
    REQUIRE(tokens.size() == 47);
    CHECK(tokens[0].type == TokType::KW_TYPE);
    CHECK(tokens[1].type == TokType::IDENTIFIER);  CHECK(tokens[1].lexeme == "Bird");
    CHECK(tokens[2].type == TokType::LBRACE);
    CHECK(tokens[3].type == TokType::RBRACE);
    CHECK(tokens[4].type == TokType::KW_TYPE);
    CHECK(tokens[5].type == TokType::IDENTIFIER);  CHECK(tokens[5].lexeme == "Plane");
    CHECK(tokens[6].type == TokType::LBRACE);
    CHECK(tokens[7].type == TokType::RBRACE);
    CHECK(tokens[8].type == TokType::KW_TYPE);
    CHECK(tokens[9].type == TokType::IDENTIFIER);  CHECK(tokens[9].lexeme == "Superman");
    CHECK(tokens[10].type == TokType::LBRACE);
    CHECK(tokens[11].type == TokType::RBRACE);
    CHECK(tokens[12].type == TokType::KW_LET);
    CHECK(tokens[13].type == TokType::IDENTIFIER); CHECK(tokens[13].lexeme == "x");
    CHECK(tokens[14].type == TokType::EQUAL);
    CHECK(tokens[15].type == TokType::KW_NEW);
    CHECK(tokens[16].type == TokType::IDENTIFIER); CHECK(tokens[16].lexeme == "Superman");
    CHECK(tokens[17].type == TokType::LPAREN);
    CHECK(tokens[18].type == TokType::RPAREN);
    CHECK(tokens[19].type == TokType::KW_IN);
    CHECK(tokens[20].type == TokType::KW_IF);
    CHECK(tokens[21].type == TokType::LPAREN);
    CHECK(tokens[22].type == TokType::IDENTIFIER); CHECK(tokens[22].lexeme == "x");
    CHECK(tokens[23].type == TokType::KW_IS);
    CHECK(tokens[24].type == TokType::IDENTIFIER); CHECK(tokens[24].lexeme == "Bird");
    CHECK(tokens[25].type == TokType::RPAREN);
    CHECK(tokens[26].type == TokType::IDENTIFIER); CHECK(tokens[26].lexeme == "print");
    CHECK(tokens[27].type == TokType::LPAREN);
    CHECK(tokens[28].type == TokType::STRING);     CHECK(tokens[28].lexeme == "bird");
    CHECK(tokens[29].type == TokType::RPAREN);
    CHECK(tokens[30].type == TokType::KW_ELIF);
    CHECK(tokens[31].type == TokType::LPAREN);
    CHECK(tokens[32].type == TokType::IDENTIFIER); CHECK(tokens[32].lexeme == "x");
    CHECK(tokens[33].type == TokType::KW_IS);
    CHECK(tokens[34].type == TokType::IDENTIFIER); CHECK(tokens[34].lexeme == "Plane");
    CHECK(tokens[35].type == TokType::RPAREN);
    CHECK(tokens[36].type == TokType::IDENTIFIER); CHECK(tokens[36].lexeme == "print");
    CHECK(tokens[37].type == TokType::LPAREN);
    CHECK(tokens[38].type == TokType::STRING);     CHECK(tokens[38].lexeme == "plane");
    CHECK(tokens[39].type == TokType::RPAREN);
    CHECK(tokens[40].type == TokType::KW_ELSE);
    CHECK(tokens[41].type == TokType::IDENTIFIER); CHECK(tokens[41].lexeme == "print");
    CHECK(tokens[42].type == TokType::LPAREN);
    CHECK(tokens[43].type == TokType::STRING);     CHECK(tokens[43].lexeme == "Superman");
    CHECK(tokens[44].type == TokType::RPAREN);
    CHECK(tokens[45].type == TokType::SEMICOLON);
    CHECK(tokens[46].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: all arithmetic operators including modulo") {
    auto tokens = tokenize("a + b - c * d / e ^ f % g");
    REQUIRE(tokens.size() == 14);
    CHECK(tokens[0].type == TokType::IDENTIFIER); CHECK(tokens[0].lexeme == "a");
    CHECK(tokens[1].type == TokType::PLUS);
    CHECK(tokens[2].type == TokType::IDENTIFIER); CHECK(tokens[2].lexeme == "b");
    CHECK(tokens[3].type == TokType::MINUS);
    CHECK(tokens[4].type == TokType::IDENTIFIER); CHECK(tokens[4].lexeme == "c");
    CHECK(tokens[5].type == TokType::STAR);
    CHECK(tokens[6].type == TokType::IDENTIFIER); CHECK(tokens[6].lexeme == "d");
    CHECK(tokens[7].type == TokType::SLASH);
    CHECK(tokens[8].type == TokType::IDENTIFIER); CHECK(tokens[8].lexeme == "e");
    CHECK(tokens[9].type == TokType::CARET);
    CHECK(tokens[10].type == TokType::IDENTIFIER); CHECK(tokens[10].lexeme == "f");
    CHECK(tokens[11].type == TokType::MOD);
    CHECK(tokens[12].type == TokType::IDENTIFIER); CHECK(tokens[12].lexeme == "g");
    CHECK(tokens[13].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: gcd function with modulo and while") {
    auto tokens = tokenize("function gcd(a, b) => while (a > 0) let m = a % b in { b := a; a := m; };");
    REQUIRE(tokens.size() == 33);
    CHECK(tokens[0].type == TokType::KW_FUNCTION);
    CHECK(tokens[1].type == TokType::IDENTIFIER); CHECK(tokens[1].lexeme == "gcd");
    CHECK(tokens[2].type == TokType::LPAREN);
    CHECK(tokens[3].type == TokType::IDENTIFIER); CHECK(tokens[3].lexeme == "a");
    CHECK(tokens[4].type == TokType::COMMA);
    CHECK(tokens[5].type == TokType::IDENTIFIER); CHECK(tokens[5].lexeme == "b");
    CHECK(tokens[6].type == TokType::RPAREN);
    CHECK(tokens[7].type == TokType::DARROW);
    CHECK(tokens[8].type == TokType::KW_WHILE);
    CHECK(tokens[9].type == TokType::LPAREN);
    CHECK(tokens[10].type == TokType::IDENTIFIER); CHECK(tokens[10].lexeme == "a");
    CHECK(tokens[11].type == TokType::GREATER);
    CHECK(tokens[12].type == TokType::NUMBER);    CHECK(tokens[12].lexeme == "0");
    CHECK(tokens[13].type == TokType::RPAREN);
    CHECK(tokens[14].type == TokType::KW_LET);
    CHECK(tokens[15].type == TokType::IDENTIFIER); CHECK(tokens[15].lexeme == "m");
    CHECK(tokens[16].type == TokType::EQUAL);
    CHECK(tokens[17].type == TokType::IDENTIFIER); CHECK(tokens[17].lexeme == "a");
    CHECK(tokens[18].type == TokType::MOD);
    CHECK(tokens[19].type == TokType::IDENTIFIER); CHECK(tokens[19].lexeme == "b");
    CHECK(tokens[20].type == TokType::KW_IN);
    CHECK(tokens[21].type == TokType::LBRACE);
    CHECK(tokens[22].type == TokType::IDENTIFIER); CHECK(tokens[22].lexeme == "b");
    CHECK(tokens[23].type == TokType::ASSIGN);
    CHECK(tokens[24].type == TokType::IDENTIFIER); CHECK(tokens[24].lexeme == "a");
    CHECK(tokens[25].type == TokType::SEMICOLON);
    CHECK(tokens[26].type == TokType::IDENTIFIER); CHECK(tokens[26].lexeme == "a");
    CHECK(tokens[27].type == TokType::ASSIGN);
    CHECK(tokens[28].type == TokType::IDENTIFIER); CHECK(tokens[28].lexeme == "m");
    CHECK(tokens[29].type == TokType::SEMICOLON);
    CHECK(tokens[30].type == TokType::RBRACE);
    CHECK(tokens[31].type == TokType::SEMICOLON);
    CHECK(tokens[32].type == TokType::END_OF_FILE);
}

static std::vector<Token> tokenizeFile(const std::string& path) {
    std::ifstream file(path);
    REQUIRE(file.is_open());
    Lexer lexer(file);
    std::vector<Token> tokens;
    Token tok = lexer.getNextToken();
    while (tok.type != TokType::END_OF_FILE) {
        tokens.push_back(tok);
        tok = lexer.getNextToken();
    }
    tokens.push_back(tok);
    return tokens;
}

TEST_CASE("integration: global_assign.hulk - simple variable") {
    auto tokens = tokenizeFile("tests/programs/variables/global_assign.hulk");
    REQUIRE(tokens.size() == 7);
    CHECK(tokens[0].type == TokType::LBRACE);
    CHECK(tokens[1].type == TokType::IDENTIFIER); CHECK(tokens[1].lexeme == "x");
    CHECK(tokens[2].type == TokType::EQUAL);
    CHECK(tokens[3].type == TokType::NUMBER);     CHECK(tokens[3].lexeme == "5");
    CHECK(tokens[4].type == TokType::SEMICOLON);
    CHECK(tokens[5].type == TokType::RBRACE);
    CHECK(tokens[6].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: let_print.hulk - let-in expression") {
    auto tokens = tokenizeFile("tests/programs/control-flow/let_print.hulk");
    REQUIRE(tokens.size() == 11);
    CHECK(tokens[0].type == TokType::KW_LET);
    CHECK(tokens[1].type == TokType::IDENTIFIER); CHECK(tokens[1].lexeme == "x");
    CHECK(tokens[2].type == TokType::EQUAL);
    CHECK(tokens[3].type == TokType::NUMBER);     CHECK(tokens[3].lexeme == "42");
    CHECK(tokens[4].type == TokType::KW_IN);
    CHECK(tokens[5].type == TokType::IDENTIFIER); CHECK(tokens[5].lexeme == "print");
    CHECK(tokens[6].type == TokType::LPAREN);
    CHECK(tokens[7].type == TokType::IDENTIFIER); CHECK(tokens[7].lexeme == "x");
    CHECK(tokens[8].type == TokType::RPAREN);
    CHECK(tokens[9].type == TokType::SEMICOLON);
    CHECK(tokens[10].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: nested_ops.hulk - nested arithmetic") {
    auto tokens = tokenizeFile("tests/programs/arithmetic/nested_ops.hulk");
    REQUIRE(tokens.size() == 50);
    CHECK(tokens[0].type == TokType::IDENTIFIER); CHECK(tokens[0].lexeme == "print");
    CHECK(tokens[1].type == TokType::LPAREN);
    CHECK(tokens[2].type == TokType::LPAREN);
    CHECK(tokens[3].type == TokType::LPAREN);
    CHECK(tokens[4].type == TokType::LPAREN);
    CHECK(tokens[5].type == TokType::NUMBER);     CHECK(tokens[5].lexeme == "1");
    CHECK(tokens[6].type == TokType::PLUS);
    CHECK(tokens[7].type == TokType::NUMBER);     CHECK(tokens[7].lexeme == "2");
    CHECK(tokens[8].type == TokType::RPAREN);
    CHECK(tokens[9].type == TokType::CARET);
    CHECK(tokens[10].type == TokType::NUMBER);    CHECK(tokens[10].lexeme == "3");
    CHECK(tokens[11].type == TokType::RPAREN);
    CHECK(tokens[12].type == TokType::STAR);
    CHECK(tokens[13].type == TokType::NUMBER);    CHECK(tokens[13].lexeme == "4");
    CHECK(tokens[14].type == TokType::RPAREN);
    CHECK(tokens[15].type == TokType::SLASH);
    CHECK(tokens[16].type == TokType::NUMBER);    CHECK(tokens[16].lexeme == "5");
    CHECK(tokens[17].type == TokType::RPAREN);
    CHECK(tokens[18].type == TokType::SEMICOLON);
    CHECK(tokens[19].type == TokType::IDENTIFIER); CHECK(tokens[19].lexeme == "print");
    CHECK(tokens[20].type == TokType::LPAREN);
    CHECK(tokens[21].type == TokType::NUMBER);    CHECK(tokens[21].lexeme == "1");
    CHECK(tokens[22].type == TokType::PLUS);
    CHECK(tokens[23].type == TokType::NUMBER);    CHECK(tokens[23].lexeme == "2");
    CHECK(tokens[24].type == TokType::CARET);
    CHECK(tokens[25].type == TokType::NUMBER);    CHECK(tokens[25].lexeme == "3");
    CHECK(tokens[26].type == TokType::STAR);
    CHECK(tokens[27].type == TokType::NUMBER);    CHECK(tokens[27].lexeme == "4");
    CHECK(tokens[28].type == TokType::SLASH);
    CHECK(tokens[29].type == TokType::NUMBER);    CHECK(tokens[29].lexeme == "5");
    CHECK(tokens[30].type == TokType::RPAREN);
    CHECK(tokens[31].type == TokType::SEMICOLON);
    CHECK(tokens[32].type == TokType::IDENTIFIER); CHECK(tokens[32].lexeme == "print");
    CHECK(tokens[33].type == TokType::LPAREN);
    CHECK(tokens[34].type == TokType::NUMBER);    CHECK(tokens[34].lexeme == "1");
    CHECK(tokens[35].type == TokType::PLUS);
    CHECK(tokens[36].type == TokType::LPAREN);
    CHECK(tokens[37].type == TokType::NUMBER);    CHECK(tokens[37].lexeme == "2");
    CHECK(tokens[38].type == TokType::CARET);
    CHECK(tokens[39].type == TokType::NUMBER);    CHECK(tokens[39].lexeme == "3");
    CHECK(tokens[40].type == TokType::RPAREN);
    CHECK(tokens[41].type == TokType::STAR);
    CHECK(tokens[42].type == TokType::LPAREN);
    CHECK(tokens[43].type == TokType::NUMBER);    CHECK(tokens[43].lexeme == "4");
    CHECK(tokens[44].type == TokType::SLASH);
    CHECK(tokens[45].type == TokType::NUMBER);    CHECK(tokens[45].lexeme == "5");
    CHECK(tokens[46].type == TokType::RPAREN);
    CHECK(tokens[47].type == TokType::RPAREN);
    CHECK(tokens[48].type == TokType::SEMICOLON);
    CHECK(tokens[49].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: function_tan.hulk - function definition") {
    auto tokens = tokenizeFile("tests/programs/functions/function_tan.hulk");
    REQUIRE(tokens.size() == 27);
    CHECK(tokens[0].type == TokType::KW_FUNCTION);
    CHECK(tokens[1].type == TokType::IDENTIFIER); CHECK(tokens[1].lexeme == "tan");
    CHECK(tokens[2].type == TokType::LPAREN);
    CHECK(tokens[3].type == TokType::IDENTIFIER); CHECK(tokens[3].lexeme == "x");
    CHECK(tokens[4].type == TokType::RPAREN);
    CHECK(tokens[5].type == TokType::DARROW);
    CHECK(tokens[6].type == TokType::IDENTIFIER); CHECK(tokens[6].lexeme == "sin");
    CHECK(tokens[7].type == TokType::LPAREN);
    CHECK(tokens[8].type == TokType::IDENTIFIER); CHECK(tokens[8].lexeme == "x");
    CHECK(tokens[9].type == TokType::RPAREN);
    CHECK(tokens[10].type == TokType::SLASH);
    CHECK(tokens[11].type == TokType::IDENTIFIER); CHECK(tokens[11].lexeme == "cos");
    CHECK(tokens[12].type == TokType::LPAREN);
    CHECK(tokens[13].type == TokType::IDENTIFIER); CHECK(tokens[13].lexeme == "x");
    CHECK(tokens[14].type == TokType::RPAREN);
    CHECK(tokens[15].type == TokType::SEMICOLON);
    CHECK(tokens[16].type == TokType::IDENTIFIER); CHECK(tokens[16].lexeme == "print");
    CHECK(tokens[17].type == TokType::LPAREN);
    CHECK(tokens[18].type == TokType::IDENTIFIER); CHECK(tokens[18].lexeme == "tan");
    CHECK(tokens[19].type == TokType::LPAREN);
    CHECK(tokens[20].type == TokType::IDENTIFIER); CHECK(tokens[20].lexeme == "PI");
    CHECK(tokens[21].type == TokType::SLASH);
    CHECK(tokens[22].type == TokType::NUMBER);    CHECK(tokens[22].lexeme == "2");
    CHECK(tokens[23].type == TokType::RPAREN);
    CHECK(tokens[24].type == TokType::RPAREN);
    CHECK(tokens[25].type == TokType::SEMICOLON);
    CHECK(tokens[26].type == TokType::END_OF_FILE);
}

TEST_CASE("integration: if_modulo.hulk - let-in with if-else") {
    auto tokens = tokenizeFile("tests/programs/control-flow/if_modulo.hulk");
    REQUIRE(tokens.size() == 24);
    CHECK(tokens[0].type == TokType::KW_LET);
    CHECK(tokens[1].type == TokType::IDENTIFIER); CHECK(tokens[1].lexeme == "a");
    CHECK(tokens[2].type == TokType::EQUAL);
    CHECK(tokens[3].type == TokType::NUMBER);     CHECK(tokens[3].lexeme == "42");
    CHECK(tokens[4].type == TokType::KW_IN);
    CHECK(tokens[5].type == TokType::KW_IF);
    CHECK(tokens[6].type == TokType::LPAREN);
    CHECK(tokens[7].type == TokType::IDENTIFIER); CHECK(tokens[7].lexeme == "a");
    CHECK(tokens[8].type == TokType::MOD);       CHECK(tokens[8].lexeme == "%");
    CHECK(tokens[9].type == TokType::NUMBER);     CHECK(tokens[9].lexeme == "2");
    CHECK(tokens[10].type == TokType::EQ);
    CHECK(tokens[11].type == TokType::NUMBER);    CHECK(tokens[11].lexeme == "0");
    CHECK(tokens[12].type == TokType::RPAREN);
    CHECK(tokens[13].type == TokType::IDENTIFIER); CHECK(tokens[13].lexeme == "print");
    CHECK(tokens[14].type == TokType::LPAREN);
    CHECK(tokens[15].type == TokType::STRING);    CHECK(tokens[15].lexeme == "Even");
    CHECK(tokens[16].type == TokType::RPAREN);
    CHECK(tokens[17].type == TokType::KW_ELSE);
    CHECK(tokens[18].type == TokType::IDENTIFIER); CHECK(tokens[18].lexeme == "print");
    CHECK(tokens[19].type == TokType::LPAREN);
    CHECK(tokens[20].type == TokType::STRING);    CHECK(tokens[20].lexeme == "Odd");
    CHECK(tokens[21].type == TokType::RPAREN);
    CHECK(tokens[22].type == TokType::SEMICOLON);
    CHECK(tokens[23].type == TokType::END_OF_FILE);
}
