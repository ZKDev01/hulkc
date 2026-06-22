#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>

enum class TokType
{
    KW_FUNCTION, KW_TYPE, KW_INHERITS, KW_NEW, KW_SELF, KW_BASE,
    KW_LET, KW_IN, KW_IF, KW_ELIF, KW_ELSE, KW_WHILE, KW_FOR,
    KW_PROTOCOL, KW_DEF, KW_TRUE, KW_FALSE, KW_IS, KW_AS, KW_EXTENDS, KW_NULL,

    IDENTIFIER, NUMBER, STRING,

    PLUS, MINUS, STAR, SLASH, CARET, AT, ATAT, MOD,
    ASSIGN, EQUAL, LESS, GREATER, LE, GE, EQ, NE,
    AND, OR, NOT, ARROW, DARROW,

    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    SEMICOLON, COMMA, DOT, COLON,

    TOKEN_ERROR, END_OF_FILE
};

struct Token
{
    TokType type;
    std::string lexeme;
    int line;
    int column;

    Token(TokType type, std::string lexeme, int line, int column)
        : type(type), lexeme(std::move(lexeme)), line(line), column(column) {}

    std::string typeToString() const
    {
        switch (type)
        {
        case TokType::KW_FUNCTION: return "KW_FUNCTION";
        case TokType::KW_TYPE: return "KW_TYPE";
        case TokType::KW_INHERITS: return "KW_INHERITS";
        case TokType::KW_NEW: return "KW_NEW";
        case TokType::KW_SELF: return "KW_SELF";
        case TokType::KW_BASE: return "KW_BASE";
        case TokType::KW_LET: return "KW_LET";
        case TokType::KW_IN: return "KW_IN";
        case TokType::KW_IF: return "KW_IF";
        case TokType::KW_ELIF: return "KW_ELIF";
        case TokType::KW_ELSE: return "KW_ELSE";
        case TokType::KW_WHILE: return "KW_WHILE";
        case TokType::KW_FOR: return "KW_FOR";
        case TokType::KW_PROTOCOL: return "KW_PROTOCOL";
        case TokType::KW_DEF: return "KW_DEF";
        case TokType::KW_TRUE: return "KW_TRUE";
        case TokType::KW_FALSE: return "KW_FALSE";
        case TokType::KW_IS: return "KW_IS";
        case TokType::KW_AS: return "KW_AS";
        case TokType::KW_EXTENDS: return "KW_EXTENDS";
        case TokType::KW_NULL: return "KW_NULL";
        case TokType::IDENTIFIER: return "IDENTIFIER";
        case TokType::NUMBER: return "NUMBER";
        case TokType::STRING: return "STRING";
        case TokType::PLUS: return "PLUS";
        case TokType::MINUS: return "MINUS";
        case TokType::STAR: return "STAR";
        case TokType::SLASH: return "SLASH";
        case TokType::CARET: return "CARET";
        case TokType::AT: return "AT";
        case TokType::ATAT: return "ATAT";
        case TokType::MOD: return "MOD";
        case TokType::ASSIGN: return "ASSIGN";
        case TokType::EQUAL: return "EQUAL";
        case TokType::LESS: return "LESS";
        case TokType::GREATER: return "GREATER";
        case TokType::LE: return "LE";
        case TokType::GE: return "GE";
        case TokType::EQ: return "EQ";
        case TokType::NE: return "NE";
        case TokType::AND: return "AND";
        case TokType::OR: return "OR";
        case TokType::NOT: return "NOT";
        case TokType::ARROW: return "ARROW";
        case TokType::DARROW: return "DARROW";
        case TokType::LPAREN: return "LPAREN";
        case TokType::RPAREN: return "RPAREN";
        case TokType::LBRACE: return "LBRACE";
        case TokType::RBRACE: return "RBRACE";
        case TokType::LBRACKET: return "LBRACKET";
        case TokType::RBRACKET: return "RBRACKET";
        case TokType::SEMICOLON: return "SEMICOLON";
        case TokType::COMMA: return "COMMA";
        case TokType::DOT: return "DOT";
        case TokType::COLON: return "COLON";
        case TokType::TOKEN_ERROR: return "TOKEN_ERROR";
        case TokType::END_OF_FILE: return "EOF";
        default: return "UNKNOWN";
        }
    }
};

#endif
