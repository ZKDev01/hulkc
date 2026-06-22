#ifndef CODE_GENERATOR_HPP
#define CODE_GENERATOR_HPP

#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include "ast/AST.hpp"
#include "ast/Visitor.hpp"

class CodeGenerator : public ASTVisitor {
public:
    std::string generate(ProgramNode* program);

private:
    std::ostringstream out;
    std::vector<std::string> stringPool;
    int tempCounter = 0;
    int labelCounter = 0;
    std::string resultVar;

    struct FuncInfo {
        std::string name;
        std::vector<std::string> params;
        std::vector<std::string> locals;
        std::string code;
    };
    struct TypeMeta {
        std::string name;
        std::string parentName;
        std::vector<std::string> allAttrs;
        std::vector<ASTNode*> attrInitNodes;
        std::vector<std::pair<std::string, std::string>> vtable;
        int numParentAttrs = 0;
    };
    std::unordered_map<std::string, TypeMeta> typeMeta;
    std::vector<std::string> orderedTypeNames;
    std::unordered_map<std::string, TypeDefNode*> typeByName;

    std::vector<FuncInfo> functionQueue;
    std::string currentCode;
    std::unordered_set<std::string> declaredVars;
    std::string currentTypeName;
    std::string currentMethodName;

    std::string newTemp();
    std::string newLabel(const std::string& prefix = "L");
    int emitString(const std::string& s);
    void emit(const std::string& line);
    TypeMeta buildTypeMeta(TypeDefNode* node);
    std::string methodFuncName(const std::string& typeName, const std::string& methodName);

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
};

#endif
