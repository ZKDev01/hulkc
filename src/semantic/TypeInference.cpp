#include "semantic/TypeInference.hpp"
#include <sstream>
#include <algorithm>

static TypeDescriptor typeReprToDescriptor(const TypeRepr& tr) {
    TypeDescriptor td;
    td.name = tr.name;
    for (auto& a : tr.typeArgs) {
        td.typeArgs.push_back(typeReprToDescriptor(a));
    }
    return td;
}

TypeInference::TypeInference(SymbolTable& syms) : symbols(syms) {}

void TypeInference::reportError(int line, int col, const std::string& msg) {
    std::ostringstream oss;
    oss << "(" << line << "," << col << ") SEMANTIC: " << msg;
    errorMessages.push_back(oss.str());
}

bool TypeInference::isVarRef(ASTNode* node, const std::string& name) {
    if (!node) return false;
    if (node->getType() == ASTNodeType::Variable) {
        return static_cast<VariableNode*>(node)->name == name;
    }
    return false;
}

bool TypeInference::isArithmeticOp(const std::string& op) {
    return op == "+" || op == "-" || op == "*" || op == "/" || op == "%" || op == "^";
}

bool TypeInference::isComparisonOp(const std::string& op) {
    return op == "<" || op == ">" || op == "<=" || op == ">=";
}

void TypeInference::collectUsage(ASTNode* node, const std::string& paramName, ParamUsage& usage) {
    if (!node) return;

    switch (node->getType()) {
        case ASTNodeType::BinaryOp: {
            auto* bin = static_cast<BinaryOpNode*>(node);
            bool leftIsParam = isVarRef(bin->left.get(), paramName);
            bool rightIsParam = isVarRef(bin->right.get(), paramName);

            if (leftIsParam || rightIsParam) {
                if (isArithmeticOp(bin->op) || isComparisonOp(bin->op)) {
                    usage.usedInArithmetic = true;
                } else if (bin->op == "@" || bin->op == "@@") {
                    usage.usedInStringConcat = true;
                } else if (bin->op == "&" || bin->op == "|") {
                    usage.usedInBoolOp = true;
                }
            }

            if (!leftIsParam) collectUsage(bin->left.get(), paramName, usage);
            if (!rightIsParam) collectUsage(bin->right.get(), paramName, usage);
            break;
        }
        case ASTNodeType::UnaryOp: {
            auto* un = static_cast<UnaryOpNode*>(node);
            if (isVarRef(un->operand.get(), paramName)) {
                if (un->op == "!") usage.usedInBoolOp = true;
                else if (un->op == "-") usage.usedInArithmetic = true;
            }
            collectUsage(un->operand.get(), paramName, usage);
            break;
        }
        case ASTNodeType::MethodCall: {
            auto* mc = static_cast<MethodCallNode*>(node);
            if (isVarRef(mc->object.get(), paramName)) {
                usage.methodCalled = mc->method;
            }
            collectUsage(mc->object.get(), paramName, usage);
            for (auto& arg : mc->args) {
                collectUsage(arg.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::Print: {
            auto* pr = static_cast<PrintNode*>(node);
            collectUsage(pr->expr.get(), paramName, usage);
            break;
        }
        case ASTNodeType::Let: {
            auto* let = static_cast<LetNode*>(node);
            for (auto& var : let->vars) {
                if (var.name != paramName) {
                    collectUsage(var.init.get(), paramName, usage);
                }
            }
            collectUsage(let->body.get(), paramName, usage);
            break;
        }
        case ASTNodeType::If: {
            auto* ifn = static_cast<IfNode*>(node);
            collectUsage(ifn->cond.get(), paramName, usage);
            collectUsage(ifn->thenExpr.get(), paramName, usage);
            collectUsage(ifn->elseExpr.get(), paramName, usage);
            break;
        }
        case ASTNodeType::While: {
            auto* wh = static_cast<WhileNode*>(node);
            collectUsage(wh->cond.get(), paramName, usage);
            collectUsage(wh->body.get(), paramName, usage);
            break;
        }
        case ASTNodeType::For: {
            auto* fr = static_cast<ForNode*>(node);
            collectUsage(fr->iterable.get(), paramName, usage);
            collectUsage(fr->body.get(), paramName, usage);
            break;
        }
        case ASTNodeType::Block: {
            auto* blk = static_cast<BlockNode*>(node);
            for (auto& e : blk->exprs) {
                collectUsage(e.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::Assignment: {
            auto* asn = static_cast<AssignmentNode*>(node);
            if (asn->name != paramName) {
                collectUsage(asn->value.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::FunctionCall: {
            auto* fc = static_cast<FunctionCallNode*>(node);
            for (size_t i = 0; i < fc->args.size(); i++) {
                if (isVarRef(fc->args[i].get(), paramName)) {
                    FunctionSymbol* func = symbols.lookupFunction(fc->name);
                    if (func && i < func->paramTypes.size()) {
                        const std::string& pt = func->paramTypes[i].name;
                        if (pt == "Number") usage.usedInArithmetic = true;
                        else if (pt == "String") usage.usedInStringConcat = true;
                        else if (pt == "Boolean") usage.usedInBoolOp = true;
                    }
                }
                collectUsage(fc->args[i].get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::AttributeAccess: {
            auto* aa = static_cast<AttributeAccessNode*>(node);
            collectUsage(aa->object.get(), paramName, usage);
            break;
        }
        case ASTNodeType::AttributeAssign: {
            auto* aas = static_cast<AttributeAssignNode*>(node);
            collectUsage(aas->object.get(), paramName, usage);
            collectUsage(aas->value.get(), paramName, usage);
            break;
        }
        case ASTNodeType::Is: {
            auto* isn = static_cast<IsNode*>(node);
            collectUsage(isn->expr.get(), paramName, usage);
            break;
        }
        case ASTNodeType::As: {
            auto* asn = static_cast<AsNode*>(node);
            collectUsage(asn->expr.get(), paramName, usage);
            break;
        }
        case ASTNodeType::New: {
            auto* newn = static_cast<NewNode*>(node);
            for (auto& arg : newn->args) {
                collectUsage(arg.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::NewArray: {
            auto* nan = static_cast<NewArrayNode*>(node);
            collectUsage(nan->size.get(), paramName, usage);
            if (nan->initExpr) {
                collectUsage(nan->initExpr.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::VectorLiteral: {
            auto* vl = static_cast<VectorLiteralNode*>(node);
            for (auto& e : vl->elements) {
                collectUsage(e.get(), paramName, usage);
            }
            break;
        }
        case ASTNodeType::IndexAccess: {
            auto* ia = static_cast<IndexAccessNode*>(node);
            collectUsage(ia->object.get(), paramName, usage);
            collectUsage(ia->index.get(), paramName, usage);
            break;
        }
        case ASTNodeType::Variable:
        case ASTNodeType::NumberLiteral:
        case ASTNodeType::StringLiteral:
        case ASTNodeType::BoolLiteral:
        case ASTNodeType::NullLiteral:
            break;
        default:
            break;
    }
}

static void collectTypeMethods(const std::vector<std::unique_ptr<TypeDefNode>>& types,
                               std::vector<MethodRef>& outMethods) {
    for (auto& type : types) {
        for (auto& method : type->methods) {
            outMethods.push_back({type->name, method->name});
        }
    }
}

std::string TypeInference::inferParamType(const ParamUsage& usage,
                                          const std::vector<MethodRef>& allMethods) {
    int categoryCount = 0;
    if (usage.usedInArithmetic) categoryCount++;
    if (usage.usedInStringConcat) categoryCount++;
    if (usage.usedInBoolOp) categoryCount++;

    if (categoryCount > 1)
        return "";

    if (usage.usedInArithmetic) return "Number";
    if (usage.usedInStringConcat) return "String";
    if (usage.usedInBoolOp) return "Boolean";

    if (!usage.methodCalled.empty()) {
        std::vector<std::string> candidates;
        for (auto& mr : allMethods) {
            if (mr.methodName == usage.methodCalled) {
                candidates.push_back(mr.typeName);
            }
        }

        TypeRegistry& registry = symbols.getTypeRegistry();
        for (auto& pair : registry.allTypes()) {
            if (pair.second.isBuiltIn) {
                for (auto& m : pair.second.methods) {
                    if (m.name == usage.methodCalled) {
                        candidates.push_back(pair.first);
                        break;
                    }
                }
            }
        }

        std::sort(candidates.begin(), candidates.end());
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

        if (candidates.size() == 1)
            return candidates[0];

        if (candidates.empty())
            return "";
    }

    return "";
}

// =================== Visitor methods ===================

void TypeInference::visit(ProgramNode* n) {
    TypeRegistry& registry = symbols.getTypeRegistry();

    for (auto& type : n->types) {
        TypeInfo info;
        info.name = type->name;
        info.parentName = type->parentName;
        info.isBuiltIn = false;
        registry.registerType(info);
    }

    collectTypeMethods(n->types, allMethods);

    // Initialize type arg info for all types
    for (auto& type : n->types) {
        TypeInfo* info = registry.getType(type->name);
        if (!info) continue;
        info->typeArgTypes.clear();
        for (auto& arg : type->typeArgs) {
            TypeDescriptor argType = arg.typeAnnotation.empty()
                ? TypeDescriptor{"Number"}
                : TypeDescriptor{arg.typeAnnotation.name};
            info->typeArgTypes.push_back(argType);
        }
    }

    // Propagate type args to children
    for (auto& type : n->types) {
        if (!type->typeArgs.empty()) continue;
        TypeInfo* info = registry.getType(type->name);
        if (!info || info->parentName == "Object") continue;
        TypeInfo* parentInfo = registry.getType(info->parentName);
        if (parentInfo) {
            info->typeArgTypes = parentInfo->typeArgTypes;
        }
    }

    // Visit global functions (body-based inference)
    for (auto& func : n->functions) {
        func->accept(*this);
    }

    // Visit types (method param inference + type arg inference)
    for (auto& type : n->types) {
        type->accept(*this);
    }

    // Visit main expression (traversal for nested functions + call-site inference)
    if (n->main) {
        n->main->accept(*this);
    }
}

void TypeInference::visit(FunctionDefNode* n) {
    std::vector<TypeDescriptor> paramTypes;

    for (auto& param : n->params) {
        if (param.typeAnnotation.empty()) {
            ParamUsage usage;
            collectUsage(n->body.get(), param.name, usage);
            std::string inferred = inferParamType(usage, allMethods);
            if (!inferred.empty()) {
                param.typeAnnotation.name = inferred;
            }
        }
        paramTypes.push_back(param.typeAnnotation.empty()
            ? TypeDescriptor{"Number"}
            : TypeDescriptor{param.typeAnnotation.name});
    }

    FunctionSymbol func;
    func.name = n->name;
    func.returnType = n->returnTypeAnnotation.empty()
        ? TypeDescriptor{"Number"}
        : TypeDescriptor{n->returnTypeAnnotation.name};
    func.paramTypes = paramTypes;
    symbols.declareFunction(func);
    functionDefs[n->name] = n;

    std::string savedFuncName = currentFuncName;
    currentFuncName = n->name;

    symbols.enterScope();
    for (size_t i = 0; i < n->params.size(); i++) {
        symbols.declareVar(n->params[i].name, paramTypes[i]);
    }
    n->body->accept(*this);
    symbols.exitScope();

    currentFuncName = savedFuncName;
}

void TypeInference::visit(TypeDefNode* n) {
    TypeRegistry& registry = symbols.getTypeRegistry();
    TypeInfo* info = registry.getType(n->name);
    if (!info) return;

    std::string savedTypeName = currentFuncName;
    currentFuncName = n->name;

    // Visit methods (infer unannotated params)
    for (auto& method : n->methods) {
        method->accept(*this);
    }

    currentFuncName = savedTypeName;

    // Infer unannotated type args
    for (size_t i = 0; i < n->typeArgs.size(); i++) {
        auto& arg = n->typeArgs[i];
        if (!arg.typeAnnotation.empty()) continue;

        ParamUsage usage;
        for (auto& method : n->methods) {
            collectUsage(method->body.get(), arg.name, usage);
        }
        for (auto& attr : n->attributes) {
            if (attr.init) {
                collectUsage(attr.init.get(), arg.name, usage);
            }
        }

        std::string inferred = inferParamType(usage, allMethods);

        // If no usage-based inference, check if the type arg is used as a
        // simple variable reference in an attribute init whose attribute has
        // a type annotation.
        if (inferred.empty()) {
            for (auto& attr : n->attributes) {
                if (!attr.typeAnnotation.empty() && attr.init &&
                    isVarRef(attr.init.get(), arg.name)) {
                    inferred = attr.typeAnnotation.name;
                    break;
                }
            }
        }

        if (!inferred.empty()) {
            arg.typeAnnotation.name = inferred;
            if (i < info->typeArgTypes.size()) {
                info->typeArgTypes[i] = {inferred};
            }
        }
    }
}

void TypeInference::visit(MethodDefNode* n) {
    symbols.enterScope();
    symbols.declareVar("self", {currentFuncName});

    for (auto& param : n->params) {
        if (param.typeAnnotation.empty()) {
            ParamUsage usage;
            collectUsage(n->body.get(), param.name, usage);
            std::string inferred = inferParamType(usage, allMethods);
            if (!inferred.empty()) {
                param.typeAnnotation.name = inferred;
            }
        }
        symbols.declareVar(param.name, param.typeAnnotation.empty()
            ? TypeDescriptor{"Number"}
            : TypeDescriptor{param.typeAnnotation.name});
    }

    n->body->accept(*this);
    symbols.exitScope();
}

void TypeInference::visit(FunctionCallNode* n) {
    // Visit args to compute their types
    std::vector<TypeDescriptor> argTypes;
    for (auto& arg : n->args) {
        arg->accept(*this);
        argTypes.push_back(currentType);
    }

    // Look up function for call-site inference
    FunctionSymbol* func = symbols.lookupFunction(n->name);
    if (func) {
        // If any param is unresolved (defaulted to Number from arithmetic
        // but actual arg is String/Boolean), update the param type and AST.
        for (size_t i = 0; i < n->args.size() && i < func->paramTypes.size(); i++) {
            if (func->paramTypes[i].name == "Number" && argTypes[i].name != "Number"
                && argTypes[i].name != "Void") {
                func->paramTypes[i] = argTypes[i];
                auto it = functionDefs.find(n->name);
                if (it != functionDefs.end() && i < it->second->params.size()
                    && it->second->params[i].typeAnnotation.empty()) {
                    it->second->params[i].typeAnnotation.name = argTypes[i].name;
                }
            }
        }
        currentType = func->returnType;
    }
}

void TypeInference::visit(MethodCallNode* n) {
    n->object->accept(*this);
    for (auto& arg : n->args) {
        arg->accept(*this);
    }
    currentType = {"Number"};
}

void TypeInference::visit(NewNode* n) {
    for (auto& arg : n->args) {
        arg->accept(*this);
    }
    currentType = {n->typeName};
}

void TypeInference::visit(NewArrayNode* n) {
    n->size->accept(*this);
    if (n->initExpr) {
        symbols.enterScope();
        symbols.declareVar(n->initVar, {"Number"});
        n->initExpr->accept(*this);
        symbols.exitScope();
    }
    TypeDescriptor vecType;
    vecType.name = "Vector";
    vecType.typeArgs.push_back(typeReprToDescriptor(n->elementType));
    currentType = vecType;
}

void TypeInference::visit(IsNode* n) {
    n->expr->accept(*this);
    currentType = {"Boolean"};
}

void TypeInference::visit(AsNode* n) {
    n->expr->accept(*this);
    currentType = {n->typeName};
}

void TypeInference::visit(AttributeAccessNode* n) {
    n->object->accept(*this);
}

void TypeInference::visit(AttributeAssignNode* n) {
    n->object->accept(*this);
    n->value->accept(*this);
}

void TypeInference::visit(NumberLiteralNode* n) {
    currentType = {"Number"};
}

void TypeInference::visit(StringLiteralNode* n) {
    currentType = {"String"};
}

void TypeInference::visit(BoolLiteralNode* n) {
    currentType = {"Boolean"};
}

void TypeInference::visit(NullLiteralNode* n) {
    currentType = {"Object"};
}

void TypeInference::visit(VectorLiteralNode* n) {
    TypeDescriptor elementType;
    if (n->isComprehension) {
        n->comprehensionIterable->accept(*this);
        TypeDescriptor iterType = currentType;
        TypeDescriptor varType;
        if (iterType.name == "Vector" && !iterType.typeArgs.empty()) {
            varType = iterType.typeArgs[0];
        } else if (iterType.name == "Number") {
            varType = {"Number"};
        } else {
            varType = {"Object"};
        }
        symbols.enterScope();
        symbols.declareVar(n->comprehensionVar, varType);
        n->comprehensionExpr->accept(*this);
        elementType = currentType;
        symbols.exitScope();
    } else {
        bool first = true;
        for (auto& elem : n->elements) {
            elem->accept(*this);
            if (first) {
                elementType = currentType;
                first = false;
            } else {
                elementType = symbols.getTypeRegistry().getLCA(elementType, currentType);
            }
        }
        if (first) {
            elementType = {"Object"};
        }
    }
    TypeDescriptor vecType;
    vecType.name = "Vector";
    vecType.typeArgs.push_back(elementType);
    currentType = vecType;
}

void TypeInference::visit(IndexAccessNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = currentType;
    if (objType.name == "Vector" && !objType.typeArgs.empty()) {
        currentType = objType.typeArgs[0];
    } else {
        currentType = {"Object"};
    }
    n->index->accept(*this);
}

void TypeInference::visit(IndexAssignNode* n) {
    n->object->accept(*this);
    n->index->accept(*this);
    n->value->accept(*this);
    currentType = {"Void"};
}

void TypeInference::visit(VariableNode* n) {
    FunctionSymbol* func = symbols.lookupFunction(n->name);
    if (func) {
        currentType = func->returnType;
        return;
    }
    Symbol* sym = symbols.lookupVar(n->name);
    if (sym) {
        currentType = sym->type;
    } else {
        currentType = {"Number"};
    }
}

void TypeInference::visit(BinaryOpNode* n) {
    n->left->accept(*this);
    TypeDescriptor leftType = currentType;
    n->right->accept(*this);

    if (isArithmeticOp(n->op) || isComparisonOp(n->op)) {
        currentType = isComparisonOp(n->op) ? TypeDescriptor{"Boolean"} : TypeDescriptor{"Number"};
    } else if (n->op == "==" || n->op == "!=") {
        currentType = {"Boolean"};
    } else if (n->op == "&" || n->op == "|") {
        currentType = {"Boolean"};
    } else if (n->op == "@" || n->op == "@@") {
        currentType = {"String"};
    }
}

void TypeInference::visit(UnaryOpNode* n) {
    n->operand->accept(*this);
    if (n->op == "!") {
        currentType = {"Boolean"};
    } else {
        currentType = {"Number"};
    }
}

void TypeInference::visit(LetNode* n) {
    symbols.enterScope();

    for (auto& var : n->vars) {
        var.init->accept(*this);

        if (!var.typeAnnotation.empty()) {
            bool isEmptyVector = var.init->getType() == ASTNodeType::VectorLiteral &&
                static_cast<VectorLiteralNode*>(var.init.get())->elements.empty() &&
                !static_cast<VectorLiteralNode*>(var.init.get())->isComprehension;

            if (isEmptyVector) {
                TypeDescriptor annType = typeReprToDescriptor(var.typeAnnotation);
                symbols.declareVar(var.name, annType);
            } else {
                symbols.declareVar(var.name, currentType);
            }
        } else {
            symbols.declareVar(var.name, currentType);
        }
    }

    n->body->accept(*this);

    symbols.exitScope();
}

void TypeInference::visit(IfNode* n) {
    n->cond->accept(*this);
    n->thenExpr->accept(*this);
    TypeDescriptor thenType = currentType;
    n->elseExpr->accept(*this);
    TypeDescriptor elseType = currentType;

    if (thenType == elseType) {
        currentType = thenType;
    } else if (elseType.name == "Void") {
        currentType = thenType;
    } else if (thenType.name == "Void") {
        currentType = elseType;
    } else {
        currentType = symbols.getTypeRegistry().getLCA(thenType, elseType);
    }
}

void TypeInference::visit(WhileNode* n) {
    n->cond->accept(*this);
    n->body->accept(*this);
    currentType = {"Void"};
}

void TypeInference::visit(ForNode* n) {
    n->iterable->accept(*this);
    TypeDescriptor iterType = currentType;
    TypeDescriptor varType;
    if (iterType.name == "Vector" && !iterType.typeArgs.empty()) {
        varType = iterType.typeArgs[0];
    } else if (iterType.name == "Number") {
        varType = {"Number"};
    } else {
        varType = {"Object"};
    }
    symbols.enterScope();
    symbols.declareVar(n->varName, varType);
    n->body->accept(*this);
    symbols.exitScope();
    currentType = {"Void"};
}

void TypeInference::visit(BlockNode* n) {
    for (auto& e : n->exprs) {
        e->accept(*this);
    }
}

void TypeInference::visit(AssignmentNode* n) {
    n->value->accept(*this);
}

void TypeInference::visit(PrintNode* n) {
    n->expr->accept(*this);
    currentType = {"Void"};
}

void TypeInference::infer(ProgramNode* program) {
    if (!program) return;
    program->accept(*this);
}
