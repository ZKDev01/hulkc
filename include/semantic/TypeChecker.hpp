#ifndef TYPE_CHECKER_HPP
#define TYPE_CHECKER_HPP

#include <string>
#include <vector>
#include "ast/AST.hpp"
#include "ast/Visitor.hpp"
#include "semantic/SymbolTable.hpp"

class TypeChecker : public ASTVisitor {
public:
    TypeChecker();
    bool check(ProgramNode* program);
    const std::vector<std::string>& errors() const { return errorMessages; }
    bool hasErrors() const { return !errorMessages.empty(); }

private:
    SymbolTable symbols;
    std::vector<std::string> errorMessages;
    TypeDescriptor inferredType;
    std::string currentTypeName;
    std::string currentMethodName;
    bool inAttrInit = false;

    void visit(NumberLiteralNode* n) override;
    void visit(StringLiteralNode* n) override;
    void visit(BoolLiteralNode* n) override;
    void visit(NullLiteralNode* n) override;
    void visit(VectorLiteralNode* n) override;
    void visit(IndexAccessNode* n) override;
    void visit(IndexAssignNode* n) override;
    void visit(VariableNode* n) override;
    void visit(BinaryOpNode* n) override;
    void visit(UnaryOpNode* n) override;
    void visit(LetNode* n) override;
    void visit(IfNode* n) override;
    void visit(WhileNode* n) override;
    void visit(ForNode* n) override;
    void visit(BlockNode* n) override;
    void visit(AssignmentNode* n) override;
    void visit(PrintNode* n) override;
    void visit(FunctionCallNode* n) override;
    void visit(MethodCallNode* n) override;
    void visit(MethodDefNode* n) override;
    void visit(TypeDefNode* n) override;
    void visit(NewNode* n) override;
    void visit(NewArrayNode* n) override;
    void visit(IsNode* n) override;
    void visit(AsNode* n) override;
    void visit(AttributeAccessNode* n) override;
    void visit(AttributeAssignNode* n) override;
    void visit(FunctionDefNode* n) override;
    void visit(ProgramNode* n) override;

    void reportError(int line, int col, const std::string& msg);
    bool checkBinaryOp(const std::string& op, const TypeDescriptor& left, const TypeDescriptor& right, int line, int col);
    bool checkUnaryOp(const std::string& op, const TypeDescriptor& operand, int line, int col);
};

#endif
