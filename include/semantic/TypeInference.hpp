#ifndef TYPE_INFERENCE_HPP
#define TYPE_INFERENCE_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <set>
#include "ast/AST.hpp"
#include "ast/Visitor.hpp"
#include "semantic/SymbolTable.hpp"

struct MethodRef {
    std::string typeName;
    std::string methodName;
};

class TypeInference : public ASTVisitor {
public:
    TypeInference(SymbolTable& symbols);
    void infer(ProgramNode* program);
    const std::vector<std::string>& errors() const { return errorMessages; }
    bool hasErrors() const { return !errorMessages.empty(); }

private:
    SymbolTable& symbols;
    std::vector<std::string> errorMessages;
    std::vector<MethodRef> allMethods;
    TypeDescriptor currentType;
    std::string currentFuncName;
    std::unordered_map<std::string, FunctionDefNode*> functionDefs;

    void reportError(int line, int col, const std::string& msg);

    static bool isVarRef(ASTNode* node, const std::string& name);
    static bool isArithmeticOp(const std::string& op);
    static bool isComparisonOp(const std::string& op);

    struct ParamUsage {
        bool usedInArithmetic = false;
        bool usedInStringConcat = false;
        bool usedInBoolOp = false;
        std::string methodCalled;
    };

    void collectUsage(ASTNode* node, const std::string& paramName, ParamUsage& usage);

    std::string inferParamType(const ParamUsage& usage,
                               const std::vector<MethodRef>& allMethods);

    // Visitor methods
    void visit(ProgramNode* n) override;
    void visit(FunctionDefNode* n) override;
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
};

#endif
