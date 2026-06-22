#ifndef VISITOR_HPP
#define VISITOR_HPP

class NumberLiteralNode;
class StringLiteralNode;
class BoolLiteralNode;
class NullLiteralNode;
class VectorLiteralNode;
class IndexAccessNode;
class IndexAssignNode;
class VariableNode;
class BinaryOpNode;
class UnaryOpNode;
class LetNode;
class IfNode;
class WhileNode;
class ForNode;
class BlockNode;
class AssignmentNode;
class PrintNode;
class FunctionCallNode;
class MethodCallNode;
class MethodDefNode;
class TypeDefNode;
class NewNode;
class NewArrayNode;
class IsNode;
class AsNode;
class AttributeAccessNode;
class FunctionDefNode;
class ProgramNode;

class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;
    virtual void visit(NumberLiteralNode* n) = 0;
    virtual void visit(StringLiteralNode* n) = 0;
    virtual void visit(BoolLiteralNode* n) = 0;
    virtual void visit(NullLiteralNode* n) = 0;
    virtual void visit(VectorLiteralNode* n) = 0;
    virtual void visit(IndexAccessNode* n) = 0;
    virtual void visit(IndexAssignNode* n) = 0;
    virtual void visit(VariableNode* n) = 0;
    virtual void visit(BinaryOpNode* n) = 0;
    virtual void visit(UnaryOpNode* n) = 0;
    virtual void visit(LetNode* n) = 0;
    virtual void visit(IfNode* n) = 0;
    virtual void visit(WhileNode* n) = 0;
    virtual void visit(ForNode* n) = 0;
    virtual void visit(BlockNode* n) = 0;
    virtual void visit(AssignmentNode* n) = 0;
    virtual void visit(PrintNode* n) = 0;
    virtual void visit(FunctionCallNode* n) = 0;
    virtual void visit(MethodCallNode* n) = 0;
    virtual void visit(MethodDefNode* n) = 0;
    virtual void visit(TypeDefNode* n) = 0;
    virtual void visit(NewNode* n) = 0;
    virtual void visit(NewArrayNode* n) = 0;
    virtual void visit(IsNode* n) = 0;
    virtual void visit(AsNode* n) = 0;
    virtual void visit(AttributeAccessNode* n) = 0;
    virtual void visit(AttributeAssignNode* n) = 0;
    virtual void visit(FunctionDefNode* n) = 0;
    virtual void visit(ProgramNode* n) = 0;
};

#endif
