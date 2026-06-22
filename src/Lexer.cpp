#include "Lexer.hpp"
#include <cctype>

const std::unordered_map<std::string, TokType> Lexer::keywords = {
    {"function", TokType::KW_FUNCTION},
    {"type", TokType::KW_TYPE},
    {"inherits", TokType::KW_INHERITS},
    {"new", TokType::KW_NEW},
    {"self", TokType::KW_SELF},
    {"base", TokType::KW_BASE},
    {"let", TokType::KW_LET},
    {"in", TokType::KW_IN},
    {"if", TokType::KW_IF},
    {"elif", TokType::KW_ELIF},
    {"else", TokType::KW_ELSE},
    {"while", TokType::KW_WHILE},
    {"for", TokType::KW_FOR},
    {"protocol", TokType::KW_PROTOCOL},
    {"def", TokType::KW_DEF},
    {"true", TokType::KW_TRUE},
    {"false", TokType::KW_FALSE},
    {"is", TokType::KW_IS},
    {"as", TokType::KW_AS},
    {"extends", TokType::KW_EXTENDS},
    {"null", TokType::KW_NULL}};

Lexer::Lexer(std::istream &input) : input(input), line(1), col(0), currentChar(0)
{
    advance();
}

void Lexer::advance()
{
    currentChar = input.get();
    if (currentChar == '\n')
    {
        line++;
        col = 0;
    }
    else if (currentChar != EOF)
    {
        col++;
    }
}

int Lexer::peek()
{
    return input.peek();
}

bool Lexer::isAtEnd() const
{
    return currentChar == EOF;
}

void Lexer::skipWhitespaceAndComments()
{
    while (true)
    {
        while (currentChar == ' ' || currentChar == '\t' || currentChar == '\r' || currentChar == '\n')
        {
            advance();
        }

        if (isAtEnd())
            break;

        if (currentChar == '/')
        {
            int next = peek();
            if (next == '/')
            {
                advance();
                advance();
                while (currentChar != '\n' && !isAtEnd())
                {
                    advance();
                }
                continue;
            }
            if (next == '*')
            {
                advance();
                advance();
                while (!isAtEnd())
                {
                    if (currentChar == '*' && peek() == '/')
                    {
                        advance();
                        advance();
                        break;
                    }
                    advance();
                }
                continue;
            }
        }

        break;
    }
}

Token Lexer::readIdentifierOrKeyword()
{
    std::string lexeme;
    int startLine = line;
    int startCol = col;

    while (std::isalnum(static_cast<unsigned char>(currentChar)) || currentChar == '_')
    {
        lexeme += static_cast<char>(currentChar);
        advance();
    }

    auto it = keywords.find(lexeme);
    TokType type = (it != keywords.end()) ? it->second : TokType::IDENTIFIER;

    return Token(type, lexeme, startLine, startCol);
}

Token Lexer::readNumber()
{
    std::string lexeme;
    int startLine = line;
    int startCol = col;
    bool hadDot = false;

    while (std::isdigit(static_cast<unsigned char>(currentChar)) ||
           (currentChar == '.' && !hadDot))
    {
        if (currentChar == '.')
            hadDot = true;
        lexeme += static_cast<char>(currentChar);
        advance();
    }

    if (std::isalpha(static_cast<unsigned char>(currentChar)))
    {
        lexeme += static_cast<char>(currentChar);
        advance();
        return Token(TokType::TOKEN_ERROR, lexeme, startLine, startCol);
    }

    return Token(TokType::NUMBER, lexeme, startLine, startCol);
}

Token Lexer::readString()
{
    std::string lexeme;
    int startLine = line;
    int startCol = col;

    advance();

    while (currentChar != '"' && !isAtEnd())
    {
        if (currentChar == '\\')
        {
            advance();
            if (isAtEnd())
                break;
            switch (currentChar)
            {
            case '"':
                lexeme += '"';
                break;
            case 'n':
                lexeme += '\n';
                break;
            case 't':
                lexeme += '\t';
                break;
            case '\\':
                lexeme += '\\';
                break;
            default:
                return Token(TokType::TOKEN_ERROR, std::string("\\") + static_cast<char>(currentChar), startLine, startCol);
                break;
            }
            advance();
        }
        else
        {
            lexeme += static_cast<char>(currentChar);
            advance();
        }
    }

    if (isAtEnd())
    {
        return Token(TokType::TOKEN_ERROR, lexeme, startLine, startCol);
    }

    advance();
    return Token(TokType::STRING, lexeme, startLine, startCol);
}

Token Lexer::readOperatorOrPunctuation()
{
    int startLine = line;
    int startCol = col;
    char c = static_cast<char>(currentChar);

    switch (c)
    {
    case ':':
        if (peek() == '=')
        {
            advance();
            advance();
            return Token(TokType::ASSIGN, ":=", startLine, startCol);
        }
        advance();
        return Token(TokType::COLON, ":", startLine, startCol);

    case '=':
        if (peek() == '=')
        {
            advance();
            advance();
            return Token(TokType::EQ, "==", startLine, startCol);
        }
        if (peek() == '>')
        {
            advance();
            advance();
            return Token(TokType::DARROW, "=>", startLine, startCol);
        }
        advance();
        return Token(TokType::EQUAL, "=", startLine, startCol);

    case '<':
        if (peek() == '=')
        {
            advance();
            advance();
            return Token(TokType::LE, "<=", startLine, startCol);
        }
        advance();
        return Token(TokType::LESS, "<", startLine, startCol);

    case '>':
        if (peek() == '=')
        {
            advance();
            advance();
            return Token(TokType::GE, ">=", startLine, startCol);
        }
        advance();
        return Token(TokType::GREATER, ">", startLine, startCol);

    case '!':
        if (peek() == '=')
        {
            advance();
            advance();
            return Token(TokType::NE, "!=", startLine, startCol);
        }
        advance();
        return Token(TokType::NOT, "!", startLine, startCol);

    case '@':
        if (peek() == '@')
        {
            advance();
            advance();
            return Token(TokType::ATAT, "@@", startLine, startCol);
        }
        advance();
        return Token(TokType::AT, "@", startLine, startCol);

    case '-':
        if (peek() == '>')
        {
            advance();
            advance();
            return Token(TokType::ARROW, "->", startLine, startCol);
        }
        advance();
        return Token(TokType::MINUS, "-", startLine, startCol);
    }

    advance();
    switch (c)
    {
    case '+':
        return Token(TokType::PLUS, "+", startLine, startCol);
    case '*':
        return Token(TokType::STAR, "*", startLine, startCol);
    case '/':
        return Token(TokType::SLASH, "/", startLine, startCol);
    case '^':
        return Token(TokType::CARET, "^", startLine, startCol);
    case '%':
        return Token(TokType::MOD, "%", startLine, startCol);
    case '&':
        return Token(TokType::AND, "&", startLine, startCol);
    case '|':
        return Token(TokType::OR, "|", startLine, startCol);
    case '(':
        return Token(TokType::LPAREN, "(", startLine, startCol);
    case ')':
        return Token(TokType::RPAREN, ")", startLine, startCol);
    case '{':
        return Token(TokType::LBRACE, "{", startLine, startCol);
    case '}':
        return Token(TokType::RBRACE, "}", startLine, startCol);
    case '[':
        return Token(TokType::LBRACKET, "[", startLine, startCol);
    case ']':
        return Token(TokType::RBRACKET, "]", startLine, startCol);
    case ';':
        return Token(TokType::SEMICOLON, ";", startLine, startCol);
    case ',':
        return Token(TokType::COMMA, ",", startLine, startCol);
    case '.':
        return Token(TokType::DOT, ".", startLine, startCol);
    default:
        return Token(TokType::TOKEN_ERROR, std::string(1, c), startLine, startCol);
    }
}

Token Lexer::getNextToken()
{
    skipWhitespaceAndComments();

    if (isAtEnd())
    {
        return Token(TokType::END_OF_FILE, "", line, col);
    }

    if (std::isalpha(static_cast<unsigned char>(currentChar)) || currentChar == '_')
    {
        return readIdentifierOrKeyword();
    }

    if (std::isdigit(static_cast<unsigned char>(currentChar)))
    {
        return readNumber();
    }

    if (currentChar == '"')
    {
        return readString();
    }

    return readOperatorOrPunctuation();
}
