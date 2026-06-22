#ifndef C_CODE_GENERATOR_HPP
#define C_CODE_GENERATOR_HPP

#include <string>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <map>
#include "ast/AST.hpp"
#include "ast/Visitor.hpp"

class CCodeGenerator : public ASTVisitor {
public:
    std::string generate(ProgramNode* program, const std::string& outputPath = "output.c");

private:
    std::ostringstream header;
    std::ostringstream out;
    std::ostringstream footer;
    int tempCounter = 0;
    int labelCounter = 0;
    std::string resultVar;
    std::string currentTypeName;
    bool inMethod = false;
    std::string currentMethodName;
    int nextTypeTag = 0;

    std::unordered_set<std::string> declaredFunctions;
    std::unordered_set<std::string> declaredTypes;
    std::vector<std::string> functionSigs;
    std::vector<std::string> typeRegistrations;
    std::unordered_map<std::string, int> typeTagMap;
    std::map<std::string, int> methodIndices;
    std::vector<std::string> allMethodNamesList;
    std::unordered_map<std::string, TypeDefNode*> typesByName;

    std::string newTemp();
    std::string newLabel(const std::string& prefix = "L");
    std::string emitValueResult(const std::string& expr);
    std::string escapeString(const std::string& s);
    int resolveAttrIndex(const std::string& attr);
    std::string resolveMethodImpl(const std::string& typeName, const std::string& methodName);
    int computeAttrIndex(const std::string& typeName, const std::string& attrName);

    struct AttrSlot {
        std::string name;
        std::string typeName; // which type defined this attr
    };
    std::vector<AttrSlot> getAttrLayout(const std::string& typeName);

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
