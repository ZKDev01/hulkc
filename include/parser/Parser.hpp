#ifndef PARSER_HPP
#define PARSER_HPP

#include <vector>
#include <string>
#include <memory>
#include "Token.hpp"
#include "ast/AST.hpp"

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::unique_ptr<ProgramNode> parse();
    const std::vector<std::string>& errors() const { return errorMessages; }
    bool hasErrors() const { return !errorMessages.empty(); }

private:
    std::vector<Token> tokens;
    size_t pos = 0;
    std::vector<std::string> errorMessages;
    int exprMinPrec = 1;

    Token peek();
    Token advance();
    bool check(TokType type);
    bool match(TokType type);
    void expect(TokType type, const std::string& msg);
    void skipUntil(TokType type);
    void error(const std::string& msg);

    std::unique_ptr<ProgramNode> parseProgram();
    std::unique_ptr<TypeDefNode> parseTypeDef();
    std::unique_ptr<MethodDefNode> parseMethodDef();
    std::unique_ptr<FunctionDefNode> parseFunctionDef();
    std::vector<ParamDecl> parseParamListWithTypes();
    std::vector<std::string> parseParamList();
    TypeRepr parseTypeAnnotation();
    std::unique_ptr<ASTNode> parseExpression();
    std::unique_ptr<ASTNode> parseVectorLiteral();
    std::unique_ptr<ASTNode> parseLet();
    std::unique_ptr<ASTNode> parseIf();
    std::unique_ptr<ASTNode> parseWhile();
    std::unique_ptr<ASTNode> parseFor();
    std::unique_ptr<ASTNode> parseElseBranch();
    std::unique_ptr<ASTNode> parseBlock();
    std::unique_ptr<ASTNode> parseAssignmentOrExpression();
    std::unique_ptr<ASTNode> parseBinaryOp(int minPrecedence);
    std::unique_ptr<ASTNode> parseUnary();
    std::unique_ptr<ASTNode> parseCall();
    std::unique_ptr<ASTNode> parsePostfix();
    std::unique_ptr<ASTNode> parsePrimary();
    std::vector<std::unique_ptr<ASTNode>> parseArgList();

    int getPrecedence(TokType type);
    bool isBinaryOperator(TokType type);
};

#endif
