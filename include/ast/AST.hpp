#ifndef AST_HPP
#define AST_HPP

#include <string>
#include <vector>
#include <memory>

class ASTVisitor;

enum class ASTNodeType {
    Program,
    FunctionDef,
    TypeDef,
    MethodDef,
    NumberLiteral,
    StringLiteral,
    BoolLiteral,
    NullLiteral,
    Variable,
    BinaryOp,
    UnaryOp,
    Let,
    If,
    While,
    For,
    Block,
    Assignment,
    Print,
    FunctionCall,
    MethodCall,
    New,
    Is,
    As,
    AttributeAccess,
    AttributeAssign,
    VectorLiteral,
    IndexAccess,
    IndexAssign,
    NewArray
};

class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual ASTNodeType getType() const = 0;
    virtual void accept(ASTVisitor& visitor) = 0;
    int line = 0;
    int column = 0;
};

struct TypeRepr {
    std::string name;
    std::vector<TypeRepr> typeArgs;

    bool empty() const { return name.empty(); }
    std::string toString() const {
        if (typeArgs.empty()) return name;
        std::string s = name + "[";
        for (size_t i = 0; i < typeArgs.size(); i++) {
            if (i > 0) s += ",";
            s += typeArgs[i].toString();
        }
        s += "]";
        return s;
    }
};

struct VarDecl {
    std::string name;
    TypeRepr typeAnnotation;
    std::unique_ptr<ASTNode> init;
};

struct ParamDecl {
    std::string name;
    TypeRepr typeAnnotation;
};

class NumberLiteralNode : public ASTNode {
public:
    double value;
    explicit NumberLiteralNode(double v) : value(v) {}
    ASTNodeType getType() const override { return ASTNodeType::NumberLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class StringLiteralNode : public ASTNode {
public:
    std::string value;
    explicit StringLiteralNode(std::string v) : value(std::move(v)) {}
    ASTNodeType getType() const override { return ASTNodeType::StringLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class BoolLiteralNode : public ASTNode {
public:
    bool value;
    explicit BoolLiteralNode(bool v) : value(v) {}
    ASTNodeType getType() const override { return ASTNodeType::BoolLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class NullLiteralNode : public ASTNode {
public:
    NullLiteralNode() = default;
    ASTNodeType getType() const override { return ASTNodeType::NullLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class VectorLiteralNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> elements;
    // Comprehension: [expr | var in iterable]
    std::unique_ptr<ASTNode> comprehensionExpr;
    std::string comprehensionVar;
    std::unique_ptr<ASTNode> comprehensionIterable;
    bool isComprehension = false;

    explicit VectorLiteralNode(std::vector<std::unique_ptr<ASTNode>> e) : elements(std::move(e)) {}
    VectorLiteralNode(std::unique_ptr<ASTNode> expr, std::string var, std::unique_ptr<ASTNode> iter)
        : comprehensionExpr(std::move(expr)), comprehensionVar(std::move(var)),
          comprehensionIterable(std::move(iter)), isComprehension(true) {}
    ASTNodeType getType() const override { return ASTNodeType::VectorLiteral; }
    void accept(ASTVisitor& visitor) override;
};

class IndexAccessNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::unique_ptr<ASTNode> index;
    IndexAccessNode(std::unique_ptr<ASTNode> o, std::unique_ptr<ASTNode> i)
        : object(std::move(o)), index(std::move(i)) {}
    ASTNodeType getType() const override { return ASTNodeType::IndexAccess; }
    void accept(ASTVisitor& visitor) override;
};

class IndexAssignNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::unique_ptr<ASTNode> index;
    std::unique_ptr<ASTNode> value;
    IndexAssignNode(std::unique_ptr<ASTNode> o, std::unique_ptr<ASTNode> i, std::unique_ptr<ASTNode> v)
        : object(std::move(o)), index(std::move(i)), value(std::move(v)) {}
    ASTNodeType getType() const override { return ASTNodeType::IndexAssign; }
    void accept(ASTVisitor& visitor) override;
};

class VariableNode : public ASTNode {
public:
    std::string name;
    explicit VariableNode(std::string n) : name(std::move(n)) {}
    ASTNodeType getType() const override { return ASTNodeType::Variable; }
    void accept(ASTVisitor& visitor) override;
};

class BinaryOpNode : public ASTNode {
public:
    std::string op;
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;
    BinaryOpNode(std::string o, std::unique_ptr<ASTNode> l, std::unique_ptr<ASTNode> r)
        : op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
    ASTNodeType getType() const override { return ASTNodeType::BinaryOp; }
    void accept(ASTVisitor& visitor) override;
};

class UnaryOpNode : public ASTNode {
public:
    std::string op;
    std::unique_ptr<ASTNode> operand;
    UnaryOpNode(std::string o, std::unique_ptr<ASTNode> opnd)
        : op(std::move(o)), operand(std::move(opnd)) {}
    ASTNodeType getType() const override { return ASTNodeType::UnaryOp; }
    void accept(ASTVisitor& visitor) override;
};

class LetNode : public ASTNode {
public:
    std::vector<VarDecl> vars;
    std::unique_ptr<ASTNode> body;
    LetNode(std::vector<VarDecl> v, std::unique_ptr<ASTNode> b)
        : vars(std::move(v)), body(std::move(b)) {}
    ASTNodeType getType() const override { return ASTNodeType::Let; }
    void accept(ASTVisitor& visitor) override;
};

class IfNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> cond;
    std::unique_ptr<ASTNode> thenExpr;
    std::unique_ptr<ASTNode> elseExpr;
    IfNode(std::unique_ptr<ASTNode> c, std::unique_ptr<ASTNode> t, std::unique_ptr<ASTNode> e)
        : cond(std::move(c)), thenExpr(std::move(t)), elseExpr(std::move(e)) {}
    ASTNodeType getType() const override { return ASTNodeType::If; }
    void accept(ASTVisitor& visitor) override;
};

class WhileNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> cond;
    std::unique_ptr<ASTNode> body;
    WhileNode(std::unique_ptr<ASTNode> c, std::unique_ptr<ASTNode> b)
        : cond(std::move(c)), body(std::move(b)) {}
    ASTNodeType getType() const override { return ASTNodeType::While; }
    void accept(ASTVisitor& visitor) override;
};

class ForNode : public ASTNode {
public:
    std::string varName;
    std::unique_ptr<ASTNode> iterable;
    std::unique_ptr<ASTNode> body;
    ForNode(std::string v, std::unique_ptr<ASTNode> i, std::unique_ptr<ASTNode> b)
        : varName(std::move(v)), iterable(std::move(i)), body(std::move(b)) {}
    ASTNodeType getType() const override { return ASTNodeType::For; }
    void accept(ASTVisitor& visitor) override;
};

class BlockNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> exprs;
    explicit BlockNode(std::vector<std::unique_ptr<ASTNode>> e) : exprs(std::move(e)) {}
    ASTNodeType getType() const override { return ASTNodeType::Block; }
    void accept(ASTVisitor& visitor) override;
};

class AssignmentNode : public ASTNode {
public:
    std::string name;
    std::unique_ptr<ASTNode> value;
    bool destructive;  // true for :=, false for =
    AssignmentNode(std::string n, std::unique_ptr<ASTNode> v, bool d = false)
        : name(std::move(n)), value(std::move(v)), destructive(d) {}
    ASTNodeType getType() const override { return ASTNodeType::Assignment; }
    void accept(ASTVisitor& visitor) override;
};

class PrintNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expr;
    explicit PrintNode(std::unique_ptr<ASTNode> e) : expr(std::move(e)) {}
    ASTNodeType getType() const override { return ASTNodeType::Print; }
    void accept(ASTVisitor& visitor) override;
};

class FunctionCallNode : public ASTNode {
public:
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> args;
    FunctionCallNode(std::string n, std::vector<std::unique_ptr<ASTNode>> a)
        : name(std::move(n)), args(std::move(a)) {}
    ASTNodeType getType() const override { return ASTNodeType::FunctionCall; }
    void accept(ASTVisitor& visitor) override;
};

class MethodCallNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string method;
    std::vector<std::unique_ptr<ASTNode>> args;
    MethodCallNode(std::unique_ptr<ASTNode> o, std::string m, std::vector<std::unique_ptr<ASTNode>> a)
        : object(std::move(o)), method(std::move(m)), args(std::move(a)) {}
    ASTNodeType getType() const override { return ASTNodeType::MethodCall; }
    void accept(ASTVisitor& visitor) override;
};

class MethodDefNode : public ASTNode {
public:
    std::string name;
    std::vector<ParamDecl> params;
    TypeRepr returnTypeAnnotation;
    std::unique_ptr<ASTNode> body;
    MethodDefNode(std::string n, std::vector<ParamDecl> p, TypeRepr r,
                  std::unique_ptr<ASTNode> b)
        : name(std::move(n)), params(std::move(p)), returnTypeAnnotation(std::move(r)),
          body(std::move(b)) {}
    ASTNodeType getType() const override { return ASTNodeType::MethodDef; }
    void accept(ASTVisitor& visitor) override;
};

class TypeDefNode : public ASTNode {
public:
    std::string name;
    std::vector<VarDecl> typeArgs;
    std::string parentName;
    std::vector<std::unique_ptr<ASTNode>> parentArgs;
    std::vector<VarDecl> attributes;
    std::vector<std::unique_ptr<MethodDefNode>> methods;
    TypeDefNode(std::string n, std::vector<VarDecl> ta, std::string pn,
                std::vector<std::unique_ptr<ASTNode>> pa,
                std::vector<VarDecl> a, std::vector<std::unique_ptr<MethodDefNode>> m)
        : name(std::move(n)), typeArgs(std::move(ta)), parentName(std::move(pn)),
          parentArgs(std::move(pa)), attributes(std::move(a)), methods(std::move(m)) {}
    ASTNodeType getType() const override { return ASTNodeType::TypeDef; }
    void accept(ASTVisitor& visitor) override;
};

class NewNode : public ASTNode {
public:
    std::string typeName;
    std::vector<std::unique_ptr<ASTNode>> args;
    NewNode(std::string tn, std::vector<std::unique_ptr<ASTNode>> a)
        : typeName(std::move(tn)), args(std::move(a)) {}
    ASTNodeType getType() const override { return ASTNodeType::New; }
    void accept(ASTVisitor& visitor) override;
};

class NewArrayNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> size;
    std::string initVar;
    std::unique_ptr<ASTNode> initExpr;
    TypeRepr elementType;

    NewArrayNode(std::unique_ptr<ASTNode> s, TypeRepr elemType)
        : size(std::move(s)), elementType(std::move(elemType)) {}
    NewArrayNode(std::unique_ptr<ASTNode> s, TypeRepr elemType,
                 std::string var, std::unique_ptr<ASTNode> expr)
        : size(std::move(s)), initVar(std::move(var)), initExpr(std::move(expr)),
          elementType(std::move(elemType)) {}
    ASTNodeType getType() const override { return ASTNodeType::NewArray; }
    void accept(ASTVisitor& visitor) override;
};

class IsNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expr;
    std::string typeName;
    IsNode(std::unique_ptr<ASTNode> e, std::string tn)
        : expr(std::move(e)), typeName(std::move(tn)) {}
    ASTNodeType getType() const override { return ASTNodeType::Is; }
    void accept(ASTVisitor& visitor) override;
};

class AsNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expr;
    std::string typeName;
    AsNode(std::unique_ptr<ASTNode> e, std::string tn)
        : expr(std::move(e)), typeName(std::move(tn)) {}
    ASTNodeType getType() const override { return ASTNodeType::As; }
    void accept(ASTVisitor& visitor) override;
};

class AttributeAccessNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string attr;
    AttributeAccessNode(std::unique_ptr<ASTNode> o, std::string a)
        : object(std::move(o)), attr(std::move(a)) {}
    ASTNodeType getType() const override { return ASTNodeType::AttributeAccess; }
    void accept(ASTVisitor& visitor) override;
};

class AttributeAssignNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string attr;
    std::unique_ptr<ASTNode> value;
    AttributeAssignNode(std::unique_ptr<ASTNode> o, std::string a, std::unique_ptr<ASTNode> v)
        : object(std::move(o)), attr(std::move(a)), value(std::move(v)) {}
    ASTNodeType getType() const override { return ASTNodeType::AttributeAssign; }
    void accept(ASTVisitor& visitor) override;
};

class FunctionDefNode : public ASTNode {
public:
    std::string name;
    std::vector<ParamDecl> params;
    TypeRepr returnTypeAnnotation;
    std::unique_ptr<ASTNode> body;
    FunctionDefNode(std::string n, std::vector<ParamDecl> p, TypeRepr r,
                    std::unique_ptr<ASTNode> b)
        : name(std::move(n)), params(std::move(p)), returnTypeAnnotation(std::move(r)),
          body(std::move(b)) {}
    ASTNodeType getType() const override { return ASTNodeType::FunctionDef; }
    void accept(ASTVisitor& visitor) override;
};

class ProgramNode : public ASTNode {
public:
    std::vector<std::unique_ptr<FunctionDefNode>> functions;
    std::vector<std::unique_ptr<TypeDefNode>> types;
    std::unique_ptr<ASTNode> main;
    ProgramNode(std::vector<std::unique_ptr<FunctionDefNode>> f,
                std::vector<std::unique_ptr<TypeDefNode>> t,
                std::unique_ptr<ASTNode> m)
        : functions(std::move(f)), types(std::move(t)), main(std::move(m)) {}
    ASTNodeType getType() const override { return ASTNodeType::Program; }
    void accept(ASTVisitor& visitor) override;
};

#endif
