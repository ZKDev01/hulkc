#include "parser/Parser.hpp"
#include <sstream>
#include <algorithm>

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)) {
    if (this->tokens.empty()) {
        this->tokens.push_back(Token(TokType::END_OF_FILE, "", 1, 0));
    } else if (this->tokens.back().type != TokType::END_OF_FILE) {
        this->tokens.push_back(Token(TokType::END_OF_FILE, "", 
            this->tokens.back().line, this->tokens.back().column));
    }
}

Token Parser::peek() {
    if (pos < tokens.size()) return tokens[pos];
    return tokens.back();
}

Token Parser::advance() {
    Token tok = peek();
    if (pos < tokens.size() - 1) pos++;
    return tok;
}

bool Parser::check(TokType type) {
    return peek().type == type;
}

bool Parser::match(TokType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

void Parser::expect(TokType type, const std::string& msg) {
    if (!match(type)) {
        error(msg);
    }
}

void Parser::skipUntil(TokType type) {
    while (!check(type) && !check(TokType::END_OF_FILE)) {
        advance();
    }
}

void Parser::error(const std::string& msg) {
    Token tok = peek();
    std::ostringstream oss;
    oss << "(" << tok.line << "," << tok.column << ") SYNTACTIC: " << msg;
    errorMessages.push_back(oss.str());
}

int Parser::getPrecedence(TokType type) {
    switch (type) {
        case TokType::OR: return 1;
        case TokType::AND: return 2;
        case TokType::EQ: case TokType::NE: return 3;
        case TokType::LESS: case TokType::GREATER:
        case TokType::LE: case TokType::GE: return 4;
        case TokType::PLUS: case TokType::MINUS: return 5;
        case TokType::STAR: case TokType::SLASH: case TokType::MOD:
        case TokType::AT: case TokType::ATAT: return 6;
        case TokType::CARET: return 7;
        default: return 0;
    }
}

bool Parser::isBinaryOperator(TokType type) {
    return type == TokType::PLUS || type == TokType::MINUS ||
           type == TokType::STAR || type == TokType::SLASH ||
           type == TokType::CARET || type == TokType::MOD ||
           type == TokType::LESS || type == TokType::GREATER ||
           type == TokType::LE || type == TokType::GE ||
           type == TokType::EQ || type == TokType::NE ||
           type == TokType::AND || type == TokType::OR ||
           type == TokType::AT || type == TokType::ATAT;
}

TypeRepr Parser::parseTypeAnnotation() {
    if (match(TokType::COLON)) {
        Token typeTok = peek();
        if (typeTok.type == TokType::IDENTIFIER) {
            advance();
            TypeRepr tr;
            tr.name = typeTok.lexeme;
            while (match(TokType::LBRACKET)) {
                TypeRepr inner = tr;
                tr.name = "Vector";
                tr.typeArgs = {inner};
                expect(TokType::RBRACKET, "Se esperaba ']' en tipo Vector");
            }
            return tr;
        }
        error("Se esperaba nombre de tipo");
    }
    return TypeRepr{};
}

std::unique_ptr<ASTNode> Parser::parseVectorLiteral() {
    advance(); // consume '['

    if (check(TokType::RBRACKET)) {
        advance();
        exprMinPrec = 1;
        return std::make_unique<VectorLiteralNode>(std::vector<std::unique_ptr<ASTNode>>());
    }

    exprMinPrec = 2;
    auto firstExpr = parseExpression();

    if (match(TokType::OR)) {
        Token varTok = peek();
        if (varTok.type != TokType::IDENTIFIER) {
            error("Se esperaba variable en comprehension");
            exprMinPrec = 1;
            return std::make_unique<VectorLiteralNode>(std::vector<std::unique_ptr<ASTNode>>());
        }
        advance();
        expect(TokType::KW_IN, "Se esperaba 'in' en comprehension");
        auto iterable = parseExpression();
        expect(TokType::RBRACKET, "Se esperaba ']' en comprehension");
        exprMinPrec = 1;
        return std::make_unique<VectorLiteralNode>(std::move(firstExpr), varTok.lexeme, std::move(iterable));
    }

    // Vector literal: [e1, e2, ...]
    std::vector<std::unique_ptr<ASTNode>> elements;
    elements.push_back(std::move(firstExpr));

    while (match(TokType::COMMA)) {
        elements.push_back(parseExpression());
    }

    expect(TokType::RBRACKET, "Se esperaba ']' en literal de vector");
    exprMinPrec = 1;

    return std::make_unique<VectorLiteralNode>(std::move(elements));
}

std::unique_ptr<ASTNode> Parser::parsePrimary() {
    Token tok = peek();

    if (check(TokType::LBRACKET)) {
        auto vecNode = parseVectorLiteral();
        vecNode->line = tok.line;
        vecNode->column = tok.column;
        return vecNode;
    }

    if (match(TokType::NUMBER)) {
        return std::make_unique<NumberLiteralNode>(std::stod(tok.lexeme));
    }

    if (match(TokType::STRING)) {
        return std::make_unique<StringLiteralNode>(tok.lexeme);
    }

    if (match(TokType::KW_TRUE)) {
        return std::make_unique<BoolLiteralNode>(true);
    }

    if (match(TokType::KW_FALSE)) {
        return std::make_unique<BoolLiteralNode>(false);
    }

    if (match(TokType::KW_NULL)) {
        return std::make_unique<NullLiteralNode>();
    }

    if (match(TokType::KW_SELF)) {
        return std::make_unique<VariableNode>("self");
    }

    if (match(TokType::KW_BASE)) {
        if (check(TokType::LPAREN)) {
            advance();
            auto args = parseArgList();
            expect(TokType::RPAREN, "Se esperaba ')' despues de argumentos");
            auto fcNode = std::make_unique<FunctionCallNode>("base", std::move(args));
            fcNode->line = tok.line;
            fcNode->column = tok.column;
            return fcNode;
        }
        return std::make_unique<VariableNode>("base");
    }

    if (check(TokType::KW_NEW)) {
        advance();
        Token nameTok = peek();
        if (nameTok.type != TokType::IDENTIFIER) {
            error("Se esperaba nombre de tipo despues de new");
            return std::make_unique<NumberLiteralNode>(0);
        }
        advance();

        if (check(TokType::LBRACKET)) {
            TypeRepr elemType;
            elemType.name = nameTok.lexeme;

            while (check(TokType::LBRACKET) && pos + 1 < tokens.size() && tokens[pos + 1].type == TokType::RBRACKET) {
                advance();
                advance();
                TypeRepr inner = elemType;
                elemType.name = "Vector";
                elemType.typeArgs = {inner};
            }

            std::unique_ptr<ASTNode> sizeExpr = nullptr;
            if (check(TokType::LBRACKET)) {
                advance();
                sizeExpr = parseExpression();
                expect(TokType::RBRACKET, "Se esperaba ']' en tamano de arreglo");
            }

            std::string initVar;
            std::unique_ptr<ASTNode> initExpr = nullptr;
            if (match(TokType::LBRACE)) {
                Token varTok = peek();
                if (varTok.type != TokType::IDENTIFIER) {
                    error("Se esperaba variable en inicializador de arreglo");
                } else {
                    advance();
                    initVar = varTok.lexeme;
                }
                expect(TokType::ARROW, "Se esperaba '->' en inicializador de arreglo");
                initExpr = parseExpression();
                expect(TokType::RBRACE, "Se esperaba '}' en inicializador de arreglo");
            }

            if (!sizeExpr) {
                error("Se esperaba tamano de arreglo");
                return std::make_unique<NumberLiteralNode>(0);
            }

            if (initExpr) {
                return std::make_unique<NewArrayNode>(std::move(sizeExpr), std::move(elemType), initVar, std::move(initExpr));
            }
            return std::make_unique<NewArrayNode>(std::move(sizeExpr), std::move(elemType));
        }

        expect(TokType::LPAREN, "Se esperaba '(' despues de nombre de tipo");
        auto args = parseArgList();
        expect(TokType::RPAREN, "Se esperaba ')' despues de argumentos");
        return std::make_unique<NewNode>(nameTok.lexeme, std::move(args));
    }

    if (match(TokType::IDENTIFIER)) {
        if (tok.lexeme == "print" && match(TokType::LPAREN)) {
            auto expr = parseExpression();
            expect(TokType::RPAREN, "Se esperaba ')' despues de print");
            auto prNode = std::make_unique<PrintNode>(std::move(expr));
            prNode->line = tok.line;
            prNode->column = tok.column;
            return prNode;
        }

        if (check(TokType::LPAREN)) {
            advance();
            auto args = parseArgList();
            expect(TokType::RPAREN, "Se esperaba ')' despues de argumentos");
            auto fcNode = std::make_unique<FunctionCallNode>(tok.lexeme, std::move(args));
            fcNode->line = tok.line;
            fcNode->column = tok.column;
            return fcNode;
        }

        auto varNode = std::make_unique<VariableNode>(tok.lexeme);
        varNode->line = tok.line;
        varNode->column = tok.column;
        return varNode;
    }

    if (match(TokType::LPAREN)) {
        auto expr = parseExpression();
        expect(TokType::RPAREN, "Se esperaba ')' para cerrar parentesis");
        return expr;
    }

    if (check(TokType::KW_IF)) {
        return parseIf();
    }

    if (check(TokType::LBRACE)) {
        bool looksLikeArray = false;
        bool blockKeyword = false;
        int depthBrace = 0;
        int depthParen = 0;
        size_t endPos = tokens.size();
        for (size_t i = pos + 1; i < tokens.size(); i++) {
            auto t = tokens[i].type;
            if (t == TokType::LBRACE) depthBrace++;
            else if (t == TokType::RBRACE) {
                if (depthBrace == 0) { endPos = i; break; }
                depthBrace--;
            } else if (t == TokType::LPAREN) depthParen++;
            else if (t == TokType::RPAREN) depthParen--;
            else if (depthBrace == 0 && depthParen == 0 && t == TokType::COMMA && !blockKeyword) {
                looksLikeArray = true;
            } else if (depthBrace == 0 && depthParen == 0 && (t == TokType::SEMICOLON || t == TokType::ARROW)) {
                break;
            } else if (depthBrace == 0 && depthParen == 0 && (t == TokType::KW_LET || t == TokType::KW_IF || t == TokType::KW_WHILE || t == TokType::KW_FOR)) {
                blockKeyword = true;
            }
        }
        if (looksLikeArray && !blockKeyword) {
            advance();
            std::vector<std::unique_ptr<ASTNode>> elements;
            if (!check(TokType::RBRACE)) {
                elements.push_back(parseExpression());
                while (match(TokType::COMMA)) {
                    elements.push_back(parseExpression());
                }
            }
            expect(TokType::RBRACE, "Se esperaba '}' para cerrar literal de arreglo");
            auto vecNode = std::make_unique<VectorLiteralNode>(std::move(elements));
            vecNode->line = tok.line;
            vecNode->column = tok.column;
            return vecNode;
        }
        return parseBlock();
    }

    if (check(TokType::KW_LET)) {
        return parseLet();
    }

    if (check(TokType::KW_WHILE)) {
        return parseWhile();
    }

    if (check(TokType::KW_FOR)) {
        return parseFor();
    }

    error("Se esperaba una expresion");
    return std::make_unique<NumberLiteralNode>(0);
}

std::unique_ptr<ASTNode> Parser::parsePostfix() {
    auto expr = parsePrimary();

    while (true) {
        if (check(TokType::DOT)) {
            advance();
            Token memberTok = peek();
            if (memberTok.type != TokType::IDENTIFIER) {
                error("Se esperaba nombre de miembro");
                break;
            }
            advance();

            if (check(TokType::LPAREN)) {
                advance();
                auto args = parseArgList();
                expect(TokType::RPAREN, "Se esperaba ')'");
                auto mcNode = std::make_unique<MethodCallNode>(std::move(expr), memberTok.lexeme, std::move(args));
                mcNode->line = memberTok.line;
                mcNode->column = memberTok.column;
                expr = std::move(mcNode);
            } else {
                expr = std::make_unique<AttributeAccessNode>(std::move(expr), memberTok.lexeme);
            }
        } else if (check(TokType::KW_IS)) {
            Token isTok = advance();
            Token typeTok = peek();
            if (typeTok.type != TokType::IDENTIFIER) {
                error("Se esperaba nombre de tipo despues de 'is'");
                break;
            }
            advance();
            auto isNode = std::make_unique<IsNode>(std::move(expr), typeTok.lexeme);
            isNode->line = isTok.line;
            isNode->column = isTok.column;
            expr = std::move(isNode);
        } else if (check(TokType::KW_AS)) {
            Token asTok = advance();
            Token typeTok = peek();
            if (typeTok.type != TokType::IDENTIFIER) {
                error("Se esperaba nombre de tipo despues de 'as'");
                break;
            }
            advance();
            auto asNode = std::make_unique<AsNode>(std::move(expr), typeTok.lexeme);
            asNode->line = asTok.line;
            asNode->column = asTok.column;
            expr = std::move(asNode);
        } else if (check(TokType::LBRACKET)) {
            advance();
            auto idx = parseExpression();
            expect(TokType::RBRACKET, "Se esperaba ']' en acceso por indice");
            auto iaNode = std::make_unique<IndexAccessNode>(std::move(expr), std::move(idx));
            iaNode->line = peek().line;
            iaNode->column = peek().column;
            expr = std::move(iaNode);
        } else {
            break;
        }
    }

    return expr;
}

std::unique_ptr<ASTNode> Parser::parseUnary() {
    if (match(TokType::NOT)) {
        auto operand = parseUnary();
        auto node = std::make_unique<UnaryOpNode>("!", std::move(operand));
        node->line = peek().line;
        node->column = peek().column;
        return node;
    }

    if (match(TokType::MINUS)) {
        auto operand = parseUnary();
        auto node = std::make_unique<UnaryOpNode>("-", std::move(operand));
        node->line = peek().line;
        node->column = peek().column;
        return node;
    }

    return parsePostfix();
}

std::unique_ptr<ASTNode> Parser::parseBinaryOp(int minPrecedence) {
    auto left = parseUnary();

    while (true) {
        Token op = peek();

        if (!isBinaryOperator(op.type)) break;

        int prec = getPrecedence(op.type);
        if (prec < minPrecedence) break;

        advance();

        int nextPrecedence = prec;
        if (op.type == TokType::CARET) {
            nextPrecedence = prec;
        } else {
            nextPrecedence = prec + 1;
        }

        auto right = parseBinaryOp(nextPrecedence);

        auto binNode = std::make_unique<BinaryOpNode>(op.lexeme, std::move(left), std::move(right));
        binNode->line = op.line;
        binNode->column = op.column;
        left = std::move(binNode);
    }

    return left;
}

std::vector<std::unique_ptr<ASTNode>> Parser::parseArgList() {
    std::vector<std::unique_ptr<ASTNode>> args;

    if (check(TokType::RPAREN)) return args;

    args.push_back(parseExpression());

    while (match(TokType::COMMA)) {
        args.push_back(parseExpression());
    }

    return args;
}

std::unique_ptr<ASTNode> Parser::parseAssignmentOrExpression() {
    auto expr = parseBinaryOp(exprMinPrec);

    if (auto* var = dynamic_cast<VariableNode*>(expr.get())) {
        if (check(TokType::ASSIGN)) {
            advance();
            auto value = parseExpression();
            return std::make_unique<AssignmentNode>(var->name, std::move(value), true);
        }
        if (check(TokType::EQUAL)) {
            advance();
            auto value = parseExpression();
            return std::make_unique<AssignmentNode>(var->name, std::move(value), false);
        }
    }

    if (auto* attr = dynamic_cast<AttributeAccessNode*>(expr.get())) {
        if (check(TokType::ASSIGN) || check(TokType::EQUAL)) {
            bool destructive = check(TokType::ASSIGN);
            advance();
            auto value = parseExpression();
            auto* mutAttr = const_cast<AttributeAccessNode*>(attr);
            auto obj = std::move(mutAttr->object);
            std::string attrName = mutAttr->attr;
            return std::make_unique<AttributeAssignNode>(std::move(obj), attrName, std::move(value));
        }
    }

    if (auto* idxAccess = dynamic_cast<IndexAccessNode*>(expr.get())) {
        if (check(TokType::ASSIGN) || check(TokType::EQUAL)) {
            advance();
            auto value = parseExpression();
            auto* mutIdx = const_cast<IndexAccessNode*>(idxAccess);
            auto obj = std::move(mutIdx->object);
            auto idx = std::move(mutIdx->index);
            return std::make_unique<IndexAssignNode>(std::move(obj), std::move(idx), std::move(value));
        }
    }

    return expr;
}

std::unique_ptr<ASTNode> Parser::parseLet() {
    advance();

    struct VarInfo {
        std::string name;
        TypeRepr typeAnnotation;
        std::unique_ptr<ASTNode> init;
    };
    std::vector<VarInfo> vars;

    while (true) {
        Token nameTok = peek();
        if (nameTok.type != TokType::IDENTIFIER && nameTok.type != TokType::KW_BASE && nameTok.type != TokType::KW_SELF) {
            error("Se esperaba nombre de variable en let");
            break;
        }
        advance();

        TypeRepr typeAnn = parseTypeAnnotation();

        expect(TokType::EQUAL, "Se esperaba '=' en declaracion de variable");

        auto init = parseExpression();
        vars.push_back({nameTok.lexeme, typeAnn, std::move(init)});

        if (!match(TokType::COMMA)) break;
    }

    expect(TokType::KW_IN, "Se esperaba 'in' despues de variables en let");

    auto body = parseExpression();

    std::vector<VarDecl> varDecls;
    for (auto& v : vars) {
        varDecls.push_back({v.name, v.typeAnnotation, std::move(v.init)});
    }

    return std::make_unique<LetNode>(std::move(varDecls), std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseElseBranch() {
    if (match(TokType::KW_ELIF)) {
        expect(TokType::LPAREN, "Se esperaba '(' despues de elif");
        auto cond = parseExpression();
        expect(TokType::RPAREN, "Se esperaba ')' despues de condicion en elif");
        auto thenExpr = parseExpression();
        auto elseExpr = parseElseBranch();
        return std::make_unique<IfNode>(std::move(cond), std::move(thenExpr), std::move(elseExpr));
    }
    if (match(TokType::KW_ELSE)) {
        return parseExpression();
    }
    return std::make_unique<NumberLiteralNode>(0);
}

std::unique_ptr<ASTNode> Parser::parseIf() {
    advance();

    expect(TokType::LPAREN, "Se esperaba '(' despues de if");
    auto cond = parseExpression();
    expect(TokType::RPAREN, "Se esperaba ')' despues de condicion");

    auto thenExpr = parseExpression();

    auto elseExpr = parseElseBranch();

    return std::make_unique<IfNode>(std::move(cond), std::move(thenExpr), std::move(elseExpr));
}

std::unique_ptr<ASTNode> Parser::parseWhile() {
    Token tok = advance();

    expect(TokType::LPAREN, "Se esperaba '(' despues de while");
    auto cond = parseExpression();
    expect(TokType::RPAREN, "Se esperaba ')' despues de condicion en while");

    auto body = parseExpression();

    auto node = std::make_unique<WhileNode>(std::move(cond), std::move(body));
    node->line = tok.line;
    node->column = tok.column;
    return node;
}

std::unique_ptr<ASTNode> Parser::parseFor() {
    advance();

    expect(TokType::LPAREN, "Se esperaba '(' despues de for");
    Token nameTok = peek();
    if (nameTok.type != TokType::IDENTIFIER && nameTok.type != TokType::KW_BASE && nameTok.type != TokType::KW_SELF) {
        error("Se esperaba nombre de variable en for");
        return std::make_unique<NumberLiteralNode>(0);
    }
    advance();

    expect(TokType::KW_IN, "Se esperaba 'in' en for");

    auto iterable = parseExpression();
    expect(TokType::RPAREN, "Se esperaba ')' despues de iterable en for");

    auto body = parseExpression();

    return std::make_unique<ForNode>(nameTok.lexeme, std::move(iterable), std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseBlock() {
    advance();

    std::vector<std::unique_ptr<ASTNode>> exprs;

    while (!check(TokType::RBRACE) && !check(TokType::END_OF_FILE)) {
        size_t before = pos;
        if (check(TokType::KW_FUNCTION)) {
            exprs.push_back(parseFunctionDef());
        } else {
            exprs.push_back(parseExpression());
        }
        if (pos == before) {
            advance();
        }
        if (!check(TokType::RBRACE) && !check(TokType::END_OF_FILE)) {
            expect(TokType::SEMICOLON, "Se esperaba ';' entre expresiones");
        } else {
            match(TokType::SEMICOLON);
        }
    }

    expect(TokType::RBRACE, "Se esperaba '}' para cerrar bloque");

    return std::make_unique<BlockNode>(std::move(exprs));
}

std::unique_ptr<ASTNode> Parser::parseExpression() {
    return parseAssignmentOrExpression();
}

std::vector<std::string> Parser::parseParamList() {
    std::vector<std::string> params;

    if (check(TokType::RPAREN)) return params;

    auto acceptParamName = [&]() -> std::string {
        Token tok = peek();
        if (tok.type == TokType::IDENTIFIER || tok.type == TokType::KW_BASE || tok.type == TokType::KW_SELF) {
            advance();
            return tok.lexeme;
        }
        error("Se esperaba nombre de parametro");
        return "";
    };

    params.push_back(acceptParamName());

    while (match(TokType::COMMA)) {
        std::string name = acceptParamName();
        if (name.empty()) break;
        params.push_back(name);
    }

    return params;
}

std::vector<ParamDecl> Parser::parseParamListWithTypes() {
    std::vector<ParamDecl> params;

    if (check(TokType::RPAREN)) return params;

    while (true) {
        Token nameTok = peek();
        if (nameTok.type == TokType::IDENTIFIER || nameTok.type == TokType::KW_BASE || nameTok.type == TokType::KW_SELF) {
            advance();
        } else {
            error("Se esperaba nombre de parametro");
            break;
        }
        std::string name = nameTok.lexeme;
        TypeRepr typeAnn = parseTypeAnnotation();
        params.push_back({name, typeAnn});
        if (!match(TokType::COMMA)) break;
    }

    return params;
}

std::unique_ptr<FunctionDefNode> Parser::parseFunctionDef() {
    advance();

    Token nameTok = peek();
    if (nameTok.type != TokType::IDENTIFIER) {
        error("Se esperaba nombre de funcion");
        return nullptr;
    }
    advance();

    expect(TokType::LPAREN, "Se esperaba '(' despues del nombre de funcion");
    auto params = parseParamListWithTypes();
    expect(TokType::RPAREN, "Se esperaba ')' despues de parametros");

    TypeRepr returnType = parseTypeAnnotation();

    if (check(TokType::LBRACE)) {
        auto body = parseBlock();
        match(TokType::SEMICOLON);
        return std::make_unique<FunctionDefNode>(nameTok.lexeme, std::move(params), returnType, std::move(body));
    }

    expect(TokType::DARROW, "Se esperaba '=>' despues de parametros");

    auto body = parseExpression();

    match(TokType::SEMICOLON);

    return std::make_unique<FunctionDefNode>(nameTok.lexeme, std::move(params), returnType, std::move(body));
}

std::unique_ptr<MethodDefNode> Parser::parseMethodDef() {
    Token nameTok = peek();
    if (nameTok.type != TokType::IDENTIFIER) {
        error("Se esperaba nombre de metodo");
        return nullptr;
    }
    advance();

    expect(TokType::LPAREN, "Se esperaba '(' despues del nombre de metodo");
    auto params = parseParamListWithTypes();
    expect(TokType::RPAREN, "Se esperaba ')' despues de parametros");

    TypeRepr returnType = parseTypeAnnotation();

    if (check(TokType::LBRACE)) {
        auto body = parseBlock();
        return std::make_unique<MethodDefNode>(nameTok.lexeme, std::move(params), returnType, std::move(body));
    }

    expect(TokType::DARROW, "Se esperaba '=>'");
    auto body = parseExpression();
    match(TokType::SEMICOLON);
    return std::make_unique<MethodDefNode>(nameTok.lexeme, std::move(params), returnType, std::move(body));
}

std::unique_ptr<TypeDefNode> Parser::parseTypeDef() {
    advance(); // consume 'type'

    Token nameTok = peek();
    if (nameTok.type != TokType::IDENTIFIER) {
        error("Se esperaba nombre de tipo");
        return nullptr;
    }
    advance();

    std::vector<VarDecl> typeArgs;
    if (check(TokType::LPAREN)) {
        advance();
        while (!check(TokType::RPAREN) && !check(TokType::END_OF_FILE)) {
            Token argTok = peek();
            if (argTok.type != TokType::IDENTIFIER && argTok.type != TokType::KW_BASE && argTok.type != TokType::KW_SELF) break;
            advance();
            std::string argName = argTok.lexeme;
            TypeRepr argType = parseTypeAnnotation();
            typeArgs.push_back({argName, argType, nullptr});
            if (!match(TokType::COMMA)) break;
        }
        expect(TokType::RPAREN, "Se esperaba ')' despues de argumentos de tipo");
    }

    std::string parentName = "Object";
    std::vector<std::unique_ptr<ASTNode>> parentArgs;
    if (match(TokType::KW_INHERITS)) {
        Token ptok = peek();
        if (ptok.type != TokType::IDENTIFIER) {
            error("Se esperaba nombre del tipo padre");
            return nullptr;
        }
        advance();
        parentName = ptok.lexeme;
        if (check(TokType::LPAREN)) {
            advance();
            if (!check(TokType::RPAREN)) {
                parentArgs.push_back(parseExpression());
                while (match(TokType::COMMA))
                    parentArgs.push_back(parseExpression());
            }
            expect(TokType::RPAREN, "Se esperaba ')' despues de argumentos del padre");
        }
    }

    expect(TokType::LBRACE, "Se esperaba '{' en definicion de tipo");

    std::vector<VarDecl> attributes;
    std::vector<std::unique_ptr<MethodDefNode>> methods;

    while (!check(TokType::RBRACE) && !check(TokType::END_OF_FILE)) {
        if (pos + 1 < tokens.size() && tokens[pos].type == TokType::IDENTIFIER &&
            tokens[pos + 1].type == TokType::LPAREN) {
            auto method = parseMethodDef();
            if (method) methods.push_back(std::move(method));
        } else if (check(TokType::IDENTIFIER)) {
            advance();
            std::string attrName = tokens[pos - 1].lexeme;
            TypeRepr attrType = parseTypeAnnotation();
            expect(TokType::EQUAL, "Se esperaba '=' en atributo");
            auto init = parseExpression();
            match(TokType::SEMICOLON);
            attributes.push_back({attrName, attrType, std::move(init)});
        } else {
            if (check(TokType::SEMICOLON)) advance();
            else break;
        }
    }

    expect(TokType::RBRACE, "Se esperaba '}' para cerrar definicion de tipo");

    return std::make_unique<TypeDefNode>(
        nameTok.lexeme, std::move(typeArgs), parentName,
        std::move(parentArgs), std::move(attributes), std::move(methods));
}

std::unique_ptr<ProgramNode> Parser::parseProgram() {
    std::vector<std::unique_ptr<FunctionDefNode>> functions;
    std::vector<std::unique_ptr<TypeDefNode>> types;
    std::unique_ptr<ASTNode> mainExpr;

    auto parseDefinitions = [&]() {
        while (check(TokType::KW_FUNCTION) || check(TokType::KW_TYPE)) {
            if (check(TokType::KW_FUNCTION)) {
                auto func = parseFunctionDef();
                if (func) {
                    functions.push_back(std::move(func));
                } else {
                    break;
                }
            } else {
                auto typeDef = parseTypeDef();
                if (typeDef) {
                    types.push_back(std::move(typeDef));
                } else {
                    break;
                }
            }
        }
    };

    parseDefinitions();

    if (!check(TokType::END_OF_FILE) && !check(TokType::KW_FUNCTION) && !check(TokType::KW_TYPE)) {
        std::vector<std::unique_ptr<ASTNode>> exprs;
        exprs.push_back(parseExpression());
        match(TokType::SEMICOLON);

        while (!check(TokType::END_OF_FILE) && !check(TokType::KW_FUNCTION) && !check(TokType::KW_TYPE)) {
            size_t before = pos;
            exprs.push_back(parseExpression());
            if (pos == before) break;
            match(TokType::SEMICOLON);
        }

        if (exprs.size() == 1) {
            mainExpr = std::move(exprs[0]);
        } else {
            mainExpr = std::make_unique<BlockNode>(std::move(exprs));
        }
    }

    parseDefinitions();

    return std::make_unique<ProgramNode>(std::move(functions), std::move(types), std::move(mainExpr));
}

std::unique_ptr<ProgramNode> Parser::parse() {
    return parseProgram();
}
