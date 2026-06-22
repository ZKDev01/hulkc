#ifndef LEXER_HPP
#define LEXER_HPP

#include <istream>
#include <string>
#include <unordered_map>
#include "Token.hpp"

class Lexer {
public:
    explicit Lexer(std::istream& input);

    Token getNextToken();

private:
    std::istream& input;
    int line;
    int col;
    int currentChar;

    void advance();
    int peek();

    void skipWhitespaceAndComments();
    Token readIdentifierOrKeyword();
    Token readNumber();
    Token readString();
    Token readOperatorOrPunctuation();

    bool isAtEnd() const;

    static const std::unordered_map<std::string, TokType> keywords;
};

#endif
