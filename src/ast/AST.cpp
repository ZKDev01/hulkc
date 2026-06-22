#include "ast/AST.hpp"
#include "ast/Visitor.hpp"

void NumberLiteralNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void StringLiteralNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void BoolLiteralNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void NullLiteralNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void VectorLiteralNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void IndexAccessNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void IndexAssignNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void VariableNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void BinaryOpNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void UnaryOpNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void LetNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void IfNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void WhileNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void ForNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void BlockNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void AssignmentNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void PrintNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void FunctionCallNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void MethodCallNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void MethodDefNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void TypeDefNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void NewNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void NewArrayNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void IsNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void AsNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void AttributeAccessNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void AttributeAssignNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void FunctionDefNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
void ProgramNode::accept(ASTVisitor& visitor) { visitor.visit(this); }
