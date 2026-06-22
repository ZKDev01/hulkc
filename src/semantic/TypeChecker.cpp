#include "semantic/TypeChecker.hpp"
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

TypeChecker::TypeChecker() : inferredType({"Number"}) {
    symbols.declareFunction({"sin",  {"Number"}, {{"Number"}}});
    symbols.declareFunction({"cos",  {"Number"}, {{"Number"}}});
    symbols.declareFunction({"tan",  {"Number"}, {{"Number"}}});
    symbols.declareFunction({"sqrt", {"Number"}, {{"Number"}}});
    symbols.declareFunction({"exp",  {"Number"}, {{"Number"}}});
    symbols.declareFunction({"log",  {"Number"}, {{"Number"}, {"Number"}}});
    symbols.declareFunction({"rand", {"Number"}, {}});
    symbols.declareFunction({"range", {"Number"}, {{"Number"}, {"Number"}}});
    symbols.declareFunction({"vector_get", {"Object"}, {{"Vector"}, {"Number"}}});
    symbols.declareFunction({"vector_set", {"Void"}, {{"Vector"}, {"Number"}, {"Object"}}});

    symbols.declareFunction({"vector_next", {"Boolean"}, {{"Vector"}}});
    symbols.declareFunction({"vector_current", {"Object"}, {{"Vector"}}});

    symbols.declareVar("PI", {"Number"});
    symbols.declareVar("E",  {"Number"});
}

void TypeChecker::reportError(int line, int col, const std::string& msg) {
    std::ostringstream oss;
    oss << "(" << line << "," << col << ") SEMANTIC: " << msg;
    errorMessages.push_back(oss.str());
}

bool TypeChecker::checkBinaryOp(const std::string& op, const TypeDescriptor& left, const TypeDescriptor& right, int line, int col) {
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%" || op == "^") {
        if (left.name != "Number" || right.name != "Number") {
            reportError(line, col, "Operador '" + op + "' requiere operandos Number");
            return false;
        }
        inferredType = {"Number"};
        return true;
    }

    if (op == "<" || op == ">" || op == "<=" || op == ">=") {
        if (left.name != "Number" || right.name != "Number") {
            reportError(line, col, "Comparacion '" + op + "' requiere operandos Number");
            return false;
        }
        inferredType = {"Boolean"};
        return true;
    }

    if (op == "==" || op == "!=") {
        bool leftPrimitive = left.name == "Number" || left.name == "String" || left.name == "Boolean";
        bool rightPrimitive = right.name == "Number" || right.name == "String" || right.name == "Boolean";
        if (leftPrimitive && rightPrimitive) {
            if (left.name != right.name) {
                reportError(line, col, "Operador '" + op + "' requiere operandos del mismo tipo primitivo");
                return false;
            }
        } else if (left.name != "Object" && right.name != "Object") {
            reportError(line, col, "Operador '" + op + "' no soportado para tipos de usuario");
            return false;
        }
        inferredType = {"Boolean"};
        return true;
    }

    if (op == "@" || op == "@@") {
        bool leftOk = left.name == "String" || left.name == "Number" || left.name == "Boolean";
        bool rightOk = right.name == "String" || right.name == "Number" || right.name == "Boolean";
        if (!leftOk || !rightOk) {
            reportError(line, col, "Operador '" + op + "' requiere String, Number o Boolean en ambos lados");
            return false;
        }
        inferredType = {"String"};
        return true;
    }

    if (op == "&" || op == "|") {
        if (left.name != "Boolean" || right.name != "Boolean") {
            reportError(line, col, "Operador logico '" + op + "' requiere operandos Bool");
            return false;
        }
        inferredType = {"Boolean"};
        return true;
    }

    reportError(line, col, "Operador desconocido '" + op + "'");
    return false;
}

bool TypeChecker::checkUnaryOp(const std::string& op, const TypeDescriptor& operand, int line, int col) {
    if (op == "!") {
        if (operand.name != "Boolean") {
            reportError(line, col, "Negacion logica '!' requiere operando Bool");
            return false;
        }
        inferredType = {"Boolean"};
        return true;
    }

    if (op == "-") {
        if (operand.name != "Number") {
            reportError(line, col, "Negacion unaria '-' requiere operando Number");
            return false;
        }
        inferredType = {"Number"};
        return true;
    }

    reportError(line, col, "Operador unario desconocido '" + op + "'");
    return false;
}

void TypeChecker::visit(NumberLiteralNode* n) {
    inferredType = {"Number"};
}

void TypeChecker::visit(StringLiteralNode* n) {
    inferredType = {"String"};
}

void TypeChecker::visit(BoolLiteralNode* n) {
    inferredType = {"Boolean"};
}

void TypeChecker::visit(NullLiteralNode* n) {
    inferredType = {"Object"};
}

void TypeChecker::visit(VectorLiteralNode* n) {
    TypeDescriptor elementType;
    if (n->isComprehension) {
        // Type-check the comprehension iterable and infer element type from expr
        n->comprehensionIterable->accept(*this);
        TypeDescriptor iterType = inferredType;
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
        elementType = inferredType;
        symbols.exitScope();
    } else {
        bool first = true;
        for (auto& elem : n->elements) {
            elem->accept(*this);
            if (first) {
                elementType = inferredType;
                first = false;
            } else {
                TypeDescriptor prev = elementType;
                elementType = symbols.getTypeRegistry().getLCA(elementType, inferredType);
                if (elementType.name == "Object" && prev.name != "Object" && inferredType.name != "Object") {
                    reportError(n->line, n->column,
                        "Los elementos del vector tienen tipos incompatibles: '"
                        + prev.name + "' y '" + inferredType.name + "'");
                }
            }
        }
        if (first) {
            elementType = {"Object"};
        }
    }
    TypeDescriptor vecType;
    vecType.name = "Vector";
    vecType.typeArgs.push_back(elementType);
    inferredType = vecType;
}

void TypeChecker::visit(IndexAccessNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = inferredType;
    if (objType.name != "Vector") {
        reportError(n->line, n->column, "Acceso por indice solo soportado para Vector, se obtuvo " + objType.name);
        inferredType = {"Object"};
        return;
    }
    n->index->accept(*this);
    if (inferredType.name != "Number") {
        reportError(n->line, n->column, "Indice debe ser Number, se obtuvo " + inferredType.name);
    }
    // Infer the element type from the type args
    if (!objType.typeArgs.empty()) {
        inferredType = objType.typeArgs[0];
    } else {
        inferredType = {"Object"};
    }
}

void TypeChecker::visit(IndexAssignNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = inferredType;
    if (objType.name != "Vector") {
        reportError(n->line, n->column, "Asignacion por indice solo soportada para Vector, se obtuvo " + objType.name);
        inferredType = {"Void"};
        return;
    }
    n->index->accept(*this);
    if (inferredType.name != "Number") {
        reportError(n->line, n->column, "Indice debe ser Number, se obtuvo " + inferredType.name);
    }
    n->value->accept(*this);
    TypeDescriptor valType = inferredType;
    TypeDescriptor elemType = objType.typeArgs.empty() ? TypeDescriptor{"Object"} : objType.typeArgs[0];
    if (!symbols.getTypeRegistry().isSubtypeOf(valType.name, elemType.name)) {
        reportError(n->line, n->column, "Tipo de valor '" + valType.name + "' no es subtipo del tipo de elemento '" + elemType.name + "'");
    }
    inferredType = {"Void"};
}

void TypeChecker::visit(VariableNode* n) {
    if (n->name == "self") {
        if (currentTypeName.empty()) {
            reportError(n->line, n->column, "'self' solo puede usarse dentro de un metodo");
            inferredType = {"Object"};
            return;
        }
        if (inAttrInit) {
            reportError(n->line, n->column, "'self' no puede usarse en inicializacion de atributos");
            inferredType = {"Object"};
            return;
        }
        inferredType = {currentTypeName};
        return;
    }

    // Check symbol table FIRST (local vars and params shadow built-in names)
    Symbol* sym = symbols.lookupVar(n->name);
    if (sym) {
        inferredType = sym->type;
        return;
    }

    if (n->name == "base") {
        if (currentTypeName.empty()) {
            reportError(n->line, n->column, "'base' solo puede usarse dentro de un metodo");
            inferredType = {"Object"};
            return;
        }
        if (inAttrInit) {
            reportError(n->line, n->column, "'base' no puede usarse en inicializacion de atributos");
            inferredType = {"Object"};
            return;
        }
        // base's type is the parent type
        TypeInfo* typeInfo = symbols.getTypeRegistry().getType(currentTypeName);
        if (typeInfo && !typeInfo->parentName.empty()) {
            inferredType = {typeInfo->parentName};
        } else {
            inferredType = {"Object"};
        }
        return;
    }

    // Check attributes of current type (accessible by name within methods)
    // Includes inherited attributes via findAttribute (walks inheritance chain)
    if (!currentTypeName.empty()) {
        VarInfo* attr = symbols.getTypeRegistry().findAttribute(currentTypeName, n->name);
        if (attr) {
            inferredType = attr->type;
            return;
        }
    }

    reportError(n->line, n->column, "Variable '" + n->name + "' no definida");
    inferredType = {"Number"};
}

void TypeChecker::visit(BinaryOpNode* n) {
    n->left->accept(*this);
    TypeDescriptor leftType = inferredType;

    n->right->accept(*this);
    TypeDescriptor rightType = inferredType;

    checkBinaryOp(n->op, leftType, rightType, n->line, n->column);
}

void TypeChecker::visit(UnaryOpNode* n) {
    n->operand->accept(*this);
    TypeDescriptor operandType = inferredType;

    checkUnaryOp(n->op, operandType, n->line, n->column);
}

void TypeChecker::visit(LetNode* n) {
    symbols.enterScope();

    for (auto& var : n->vars) {
        var.init->accept(*this);
        TypeDescriptor initType = inferredType;

        if (!var.typeAnnotation.empty()) {
            TypeDescriptor annType = typeReprToDescriptor(var.typeAnnotation);

            bool isEmptyVector = var.init->getType() == ASTNodeType::VectorLiteral &&
                static_cast<VectorLiteralNode*>(var.init.get())->elements.empty() &&
                !static_cast<VectorLiteralNode*>(var.init.get())->isComprehension;

            if (!isEmptyVector && !symbols.getTypeRegistry().isSubtypeOf(initType, annType)) {
                reportError(n->line, n->column,
                    "Variable '" + var.name + "' espera " + var.typeAnnotation.toString() +
                    " pero se obtuvo " + typeToString(initType));
            }
            symbols.declareVar(var.name, annType);
        } else {
            symbols.declareVar(var.name, initType);
        }
    }

    n->body->accept(*this);

    symbols.exitScope();
}

void TypeChecker::visit(IfNode* n) {
    n->cond->accept(*this);
    if (inferredType.name != "Boolean") {
        reportError(n->line, n->column, "Condicion de 'if' debe ser Bool, se obtuvo " + inferredType.name);
    }

    n->thenExpr->accept(*this);
    TypeDescriptor thenType = inferredType;

    n->elseExpr->accept(*this);
    TypeDescriptor elseType = inferredType;

    if (thenType == elseType) {
        inferredType = thenType;
    } else if (elseType.name == "Void") {
        inferredType = thenType;
    } else if (thenType.name == "Void") {
        inferredType = elseType;
    } else {
        inferredType = symbols.getTypeRegistry().getLCA(thenType, elseType);
    }
}

void TypeChecker::visit(WhileNode* n) {
    n->cond->accept(*this);
    if (inferredType.name != "Boolean") {
        reportError(n->line, n->column, "Condicion de 'while' debe ser Bool, se obtuvo " + inferredType.name);
    }

    n->body->accept(*this);
}

void TypeChecker::visit(ForNode* n) {
    n->iterable->accept(*this);
    TypeDescriptor iterType = inferredType;

    // Special case: range(a, b) is always iterable (handled in CodeGenerator)
    bool isRangeCall = false;
    if (auto* fc = dynamic_cast<FunctionCallNode*>(n->iterable.get())) {
        if (fc->name == "range" && fc->args.size() == 2) {
            isRangeCall = true;
        }
    }

    TypeDescriptor varType;
    if (isRangeCall) {
        varType = {"Number"};
    } else if (iterType.name == "Vector") {
        if (!iterType.typeArgs.empty()) {
            varType = iterType.typeArgs[0];
        } else {
            varType = {"Object"};
        }
    } else {
        reportError(n->line, n->column, "Tipo '" + iterType.name + "' no es iterable");
        symbols.enterScope();
        symbols.declareVar(n->varName, {"Object"});
        n->body->accept(*this);
        symbols.exitScope();
        return;
    }

    symbols.enterScope();
    symbols.declareVar(n->varName, varType);
    n->body->accept(*this);
    symbols.exitScope();
}

void TypeChecker::visit(BlockNode* n) {
    if (n->exprs.empty()) {
        inferredType = {"Void"};
        return;
    }

    symbols.enterScope();

    for (size_t i = 0; i < n->exprs.size(); i++) {
        n->exprs[i]->accept(*this);
    }

    symbols.exitScope();
}

void TypeChecker::visit(AssignmentNode* n) {
    // 'self' and 'base' cannot be assignment targets
    if (n->name == "self" || n->name == "base") {
        reportError(n->line, n->column, "'" + n->name + "' no puede ser destino de asignacion");
        inferredType = {"Object"};
        return;
    }

    n->value->accept(*this);
    TypeDescriptor valueType = inferredType;

    Symbol* sym = symbols.lookupVar(n->name);

    if (n->destructive) {
        if (!sym) {
            reportError(n->line, n->column,
                "Variable '" + n->name + "' no definida para asignacion destructiva");
            return;
        }
        if (!symbols.getTypeRegistry().isSubtypeOf(valueType.name, sym->type.name)) {
            reportError(n->line, n->column,
                "Tipo incompatible en asignacion: '" + n->name + "' es " +
                typeToString(sym->type) + " pero se asigna " + typeToString(valueType));
        }
    } else {
        if (!sym) {
            symbols.declareVar(n->name, valueType);
        } else if (!symbols.getTypeRegistry().isSubtypeOf(valueType.name, sym->type.name)) {
            reportError(n->line, n->column,
                "Tipo incompatible en asignacion: '" + n->name + "' es " +
                typeToString(sym->type) + " pero se asigna " + typeToString(valueType));
        }
    }

    inferredType = valueType;
}

void TypeChecker::visit(PrintNode* n) {
    n->expr->accept(*this);
    if (inferredType.name != "Number" && inferredType.name != "String" && inferredType.name != "Boolean") {
        reportError(n->line, n->column,
            "print requiere Number, String o Boolean, se obtuvo " + inferredType.name);
    }
    inferredType = {"Void"};
}

void TypeChecker::visit(FunctionCallNode* n) {
    if (n->name == "base") {
        if (currentMethodName.empty()) {
            reportError(n->line, n->column, "'base(...)' solo puede usarse dentro de un metodo");
            inferredType = {"Object"};
            return;
        }
        TypeInfo* typeInfo = symbols.getTypeRegistry().getType(currentTypeName);
        if (!typeInfo || typeInfo->parentName.empty()) {
            reportError(n->line, n->column, "El tipo '" + currentTypeName + "' no tiene tipo padre");
            inferredType = {"Object"};
            return;
        }
        MethodSignature* method = symbols.getTypeRegistry().findMethod(typeInfo->parentName, currentMethodName);
        if (!method) {
            reportError(n->line, n->column,
                "El metodo '" + currentMethodName + "' no existe en el tipo padre '" + typeInfo->parentName + "'");
            inferredType = {"Object"};
            return;
        }
        if (n->args.size() != method->paramTypes.size()) {
            reportError(n->line, n->column,
                "El metodo '" + currentMethodName + "' en el tipo padre espera " +
                std::to_string(method->paramTypes.size()) + " argumentos, se dieron " +
                std::to_string(n->args.size()));
            inferredType = method->returnType;
            return;
        }
        for (size_t i = 0; i < n->args.size(); i++) {
            n->args[i]->accept(*this);
            if (!symbols.getTypeRegistry().isSubtypeOf(inferredType.name, method->paramTypes[i].name)) {
                reportError(n->line, n->column,
                    "Argumento " + std::to_string(i + 1) + " de '" + currentMethodName +
                    "' en tipo padre espera " + method->paramTypes[i].name +
                    ", se obtuvo " + inferredType.name);
            }
        }
        inferredType = method->returnType;
        return;
    }

    FunctionSymbol* func = symbols.lookupFunction(n->name);
    if (!func) {
        reportError(n->line, n->column, "Funcion '" + n->name + "' no definida");
        inferredType = {"Number"};
        return;
    }

    if (n->args.size() != func->paramTypes.size()) {
        reportError(n->line, n->column,
            "Funcion '" + n->name + "' espera " + std::to_string(func->paramTypes.size()) +
            " argumentos, se dieron " + std::to_string(n->args.size()));
        inferredType = func->returnType;
        return;
    }

    for (size_t i = 0; i < n->args.size(); i++) {
        n->args[i]->accept(*this);
        if (!symbols.getTypeRegistry().isSubtypeOf(inferredType.name, func->paramTypes[i].name)) {
            reportError(n->line, n->column,
                "Argumento " + std::to_string(i + 1) + " de '" + n->name +
                "' espera " + func->paramTypes[i].name +
                ", se obtuvo " + inferredType.name);
        }
    }

    inferredType = func->returnType;
}

void TypeChecker::visit(MethodCallNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = inferredType;

    if (objType.name == "Vector" && n->method == "append") {
        if (n->args.size() != 1) {
            reportError(n->line, n->column,
                "Metodo 'append' espera 1 argumento, se dieron " + std::to_string(n->args.size()));
            inferredType = {"Number"};
            return;
        }
        n->args[0]->accept(*this);
        std::string elemType = objType.typeArgs.empty() ? "Object" : objType.typeArgs[0].name;
        if (!symbols.getTypeRegistry().isSubtypeOf(inferredType.name, elemType)) {
            reportError(n->line, n->column,
                "append espera " + elemType + ", se obtuvo " + inferredType.name);
        }
        inferredType = {"Number"};
        return;
    }

    MethodSignature* method = symbols.getTypeRegistry().findMethod(objType.name, n->method);
    if (!method) {
        reportError(n->line, n->column, "Tipo '" + objType.name + "' no tiene metodo '" + n->method + "'");
        inferredType = {"Number"};
        return;
    }

    if (n->args.size() != method->paramTypes.size()) {
        reportError(n->line, n->column,
            "Metodo '" + n->method + "' espera " + std::to_string(method->paramTypes.size()) +
            " argumentos, se dieron " + std::to_string(n->args.size()));
        inferredType = method->returnType;
        return;
    }

    for (size_t i = 0; i < n->args.size(); i++) {
        n->args[i]->accept(*this);
        if (!symbols.getTypeRegistry().isSubtypeOf(inferredType.name, method->paramTypes[i].name)) {
            reportError(n->line, n->column,
                "Argumento " + std::to_string(i + 1) + " de '" + n->method +
                "' espera " + method->paramTypes[i].name +
                ", se obtuvo " + inferredType.name);
        }
    }

    inferredType = method->returnType;
}

void TypeChecker::visit(MethodDefNode* n) {
    symbols.enterScope();

    // declare self as current type
    symbols.declareVar("self", {currentTypeName});

    // declare base as parent type
    TypeInfo* typeInfo = symbols.getTypeRegistry().getType(currentTypeName);
    if (typeInfo && !typeInfo->parentName.empty()) {
        symbols.declareVar("base", {typeInfo->parentName});
    }

    // declare params (skip self which is already declared)
    std::vector<TypeDescriptor> paramTypes;
    paramTypes.push_back({currentTypeName}); // self
    for (auto& param : n->params) {
        if (param.name == "self" || param.name == "base") {
            reportError(n->line, n->column, "'" + param.name + "' no puede usarse como nombre de parametro");
            continue;
        }
        TypeDescriptor paramType = param.typeAnnotation.empty()
            ? TypeDescriptor{"Number"}
            : typeReprToDescriptor(param.typeAnnotation);
        symbols.declareVar(param.name, paramType);
        paramTypes.push_back(paramType);
    }

    std::string savedMethodName = currentMethodName;
    currentMethodName = n->name;
    n->body->accept(*this);
    currentMethodName = savedMethodName;
    TypeDescriptor bodyType = inferredType;

    symbols.exitScope();

    // Validate return type annotation
    if (!n->returnTypeAnnotation.empty()) {
        TypeDescriptor retType = typeReprToDescriptor(n->returnTypeAnnotation);
        if (!symbols.getTypeRegistry().isSubtypeOf(bodyType, retType)) {
            reportError(n->line, n->column,
                "Metodo '" + n->name + "' espera retornar " + n->returnTypeAnnotation.toString() +
                " pero el cuerpo retorna " + typeToString(bodyType));
        }
    }

    // Store method signature for the type (exclude self from public signature)
    TypeInfo* info = symbols.getTypeRegistry().getType(currentTypeName);
    if (info) {
        MethodSignature sig;
        sig.name = n->name;
        std::vector<TypeDescriptor> userParamTypes;
        for (size_t i = 1; i < paramTypes.size(); i++) {
            userParamTypes.push_back(paramTypes[i]);
        }
        sig.paramTypes = userParamTypes;
        sig.returnType = n->returnTypeAnnotation.empty() ? bodyType : typeReprToDescriptor(n->returnTypeAnnotation);

        // Check override against parent type's methods (actual inheritance)
        TypeInfo* parentInfo = nullptr;
        if (typeInfo && !typeInfo->parentName.empty()) {
            parentInfo = symbols.getTypeRegistry().getType(typeInfo->parentName);
        }
        if (parentInfo) {
            for (auto& m : parentInfo->methods) {
                if (m.name == n->name) {
                    // Validate override: same signature
                    if (m.paramTypes.size() != sig.paramTypes.size()) {
                        reportError(n->line, n->column, "Override de '" + n->name + "' debe tener misma cantidad de parametros");
                    } else {
                        for (size_t i = 0; i < m.paramTypes.size(); i++) {
                            if (m.paramTypes[i].name != sig.paramTypes[i].name) {
                                reportError(n->line, n->column, "Override de '" + n->name + "' debe tener los mismos tipos de parametros");
                            }
                        }
                        if (m.returnType.name != sig.returnType.name) {
                            reportError(n->line, n->column, "Override de '" + n->name + "' debe tener el mismo tipo de retorno");
                        }
                    }
                    break;
                }
            }
        }

        // Add or update in current type's methods
        bool found = false;
        for (auto& m : info->methods) {
            if (m.name == n->name) {
                m = sig;
                found = true;
                break;
            }
        }
        if (!found) {
            info->methods.push_back(sig);
        }
    }
}

void TypeChecker::visit(TypeDefNode* n) {
    TypeRegistry& registry = symbols.getTypeRegistry();

    // Check parent exists (must have been registered in first pass)
    if (n->parentName != "Object" && !registry.hasType(n->parentName)) {
        reportError(n->line, n->column, "Tipo padre '" + n->parentName + "' no definido");
        return;
    }

    // Self-inheritance check
    if (n->parentName == n->name) {
        reportError(n->line, n->column, "Un tipo no puede heredar de si mismo");
        return;
    }

    // Check not inheriting from built-in types
    if (n->parentName == "Number" || n->parentName == "String" || n->parentName == "Boolean") {
        reportError(n->line, n->column, "No se puede heredar del tipo built-in '" + n->parentName + "'");
        return;
    }

    // Check not inheriting from built-in types
    if (n->parentName == "Number" || n->parentName == "String" || n->parentName == "Boolean") {
        reportError(n->line, n->column, "No se puede heredar del tipo built-in '" + n->parentName + "'");
        return;
    }

    // Get the existing type info (registered in first pass) and populate it
    TypeInfo* info = registry.getType(n->name);
    if (!info) return;

    info->attributes.clear();

    // Preserve or repopulate type args
    if (!n->typeArgs.empty()) {
        info->typeArgTypes.clear();
        for (auto& arg : n->typeArgs) {
            TypeDescriptor argType = arg.typeAnnotation.empty()
                ? TypeDescriptor{"Number"}
                : typeReprToDescriptor(arg.typeAnnotation);
            info->typeArgTypes.push_back(argType);
        }
    }

    // Process attribute initializers in scope with type args + globals
    symbols.enterScope();
    for (size_t i = 0; i < n->typeArgs.size(); i++) {
        symbols.declareVar(n->typeArgs[i].name, info->typeArgTypes[i]);
    }
    
    inAttrInit = true;
    for (auto& attr : n->attributes) {
        attr.init->accept(*this);
        TypeDescriptor initType = inferredType;

        if (!attr.typeAnnotation.empty()) {
            TypeDescriptor annType = typeReprToDescriptor(attr.typeAnnotation);

            bool isEmptyVector = attr.init->getType() == ASTNodeType::VectorLiteral &&
                static_cast<VectorLiteralNode*>(attr.init.get())->elements.empty() &&
                !static_cast<VectorLiteralNode*>(attr.init.get())->isComprehension;

            if (!isEmptyVector && !registry.isSubtypeOf(initType, annType)) {
                reportError(n->line, n->column,
                    "Atributo '" + attr.name + "' espera tipo " + attr.typeAnnotation.toString() +
                    " pero se obtuvo " + typeToString(initType));
            }
            info->attributes.push_back({attr.name, annType});
        } else {
            info->attributes.push_back({attr.name, initType});
        }
    }
    inAttrInit = false;
    symbols.exitScope();

    // Auto-create attributes for type args that don't have explicit attribute definitions
    for (size_t i = 0; i < n->typeArgs.size(); i++) {
        bool hasExplicit = false;
        for (auto& attr : n->attributes) {
            if (attr.name == n->typeArgs[i].name) {
                hasExplicit = true;
                break;
            }
        }
        if (!hasExplicit) {
            info->attributes.push_back({n->typeArgs[i].name, info->typeArgTypes[i]});
        }
    }

    // Check parent constructor args (evaluated in child's type args scope)
    if (n->parentName != "Object" && !n->parentArgs.empty()) {
        TypeInfo* parentInfo = registry.getType(n->parentName);
        if (parentInfo) {
            if (n->parentArgs.size() != parentInfo->typeArgTypes.size()) {
                reportError(n->line, n->column,
                    "Tipo padre '" + n->parentName + "' espera " +
                    std::to_string(parentInfo->typeArgTypes.size()) +
                    " argumentos, se dieron " + std::to_string(n->parentArgs.size()));
            } else {
                // Evaluate parent args in child's type args scope
                symbols.enterScope();
                for (size_t i = 0; i < n->typeArgs.size(); i++) {
                    symbols.declareVar(n->typeArgs[i].name, info->typeArgTypes[i]);
                }
                for (size_t i = 0; i < n->parentArgs.size(); i++) {
                    n->parentArgs[i]->accept(*this);
                    if (!registry.isSubtypeOf(inferredType.name, parentInfo->typeArgTypes[i].name)) {
                        reportError(n->line, n->column,
                            "Argumento " + std::to_string(i + 1) + " del padre '" +
                            n->parentName + "' espera " + parentInfo->typeArgTypes[i].name +
                            ", se obtuvo " + inferredType.name);
                    }
                }
                symbols.exitScope();
            }
        }
    }

    // Process methods
    std::string savedTypeName = currentTypeName;
    currentTypeName = n->name;
    for (auto& method : n->methods) {
        method->accept(*this);
    }
    currentTypeName = savedTypeName;
}

void TypeChecker::visit(NewNode* n) {
    TypeRegistry& registry = symbols.getTypeRegistry();

    if (!registry.hasType(n->typeName)) {
        reportError(n->line, n->column, "Tipo '" + n->typeName + "' no definido");
        inferredType = {"Object"};
        return;
    }

    TypeInfo* info = registry.getType(n->typeName);
    if (info && n->args.size() != info->typeArgTypes.size()) {
        reportError(n->line, n->column,
            "Tipo '" + n->typeName + "' espera " + std::to_string(info->typeArgTypes.size()) +
            " argumentos, se dieron " + std::to_string(n->args.size()));
    }

    // Check argument types
    if (info) {
        for (size_t i = 0; i < n->args.size() && i < info->typeArgTypes.size(); i++) {
            n->args[i]->accept(*this);
            if (inferredType.name != "Object" && !registry.isSubtypeOf(inferredType.name, info->typeArgTypes[i].name)) {
                reportError(n->line, n->column,
                    "Argumento " + std::to_string(i + 1) + " de '" + n->typeName +
                    "' espera " + info->typeArgTypes[i].name +
                    ", se obtuvo " + inferredType.name);
            }
        }
    }

    inferredType = {n->typeName};
}

void TypeChecker::visit(NewArrayNode* n) {
    n->size->accept(*this);
    if (inferredType.name != "Number") {
        reportError(n->line, n->column, "Tamano de arreglo debe ser Number, se obtuvo " + inferredType.name);
    }

    if (n->initExpr) {
        symbols.enterScope();
        symbols.declareVar(n->initVar, {"Number"});
        n->initExpr->accept(*this);
        TypeDescriptor initType = inferredType;
        TypeDescriptor elemType = typeReprToDescriptor(n->elementType);
        TypeRegistry& registry = symbols.getTypeRegistry();
        if (!registry.isSubtypeOf(initType.name, elemType.name)) {
            reportError(n->line, n->column,
                "Expresion de inicializacion tiene tipo " + initType.name +
                " pero se esperaba " + elemType.name);
        }
        symbols.exitScope();
    }

    TypeDescriptor vecType;
    vecType.name = "Vector";
    vecType.typeArgs.push_back(typeReprToDescriptor(n->elementType));
    inferredType = vecType;
}

void TypeChecker::visit(IsNode* n) {
    n->expr->accept(*this);
    TypeDescriptor exprType = inferredType;

    TypeRegistry& registry = symbols.getTypeRegistry();
    if (!registry.hasType(n->typeName)) {
        reportError(n->line, n->column, "Tipo '" + n->typeName + "' no definido");
    } else {
        if (!registry.isSubtypeOf(exprType.name, n->typeName) &&
            !registry.isSubtypeOf(n->typeName, exprType.name)) {
            reportError(n->line, n->column,
                "Tipos '" + exprType.name + "' y '" + n->typeName + "' no estan relacionados en la jerarquia");
        }
    }

    inferredType = {"Boolean"};
}

void TypeChecker::visit(AsNode* n) {
    n->expr->accept(*this);
    TypeDescriptor exprType = inferredType;

    TypeRegistry& registry = symbols.getTypeRegistry();
    if (!registry.hasType(n->typeName)) {
        reportError(n->line, n->column, "Tipo '" + n->typeName + "' no definido");
        inferredType = {"Object"};
        return;
    }

    if (!registry.isSubtypeOf(exprType.name, n->typeName) &&
        !registry.isSubtypeOf(n->typeName, exprType.name)) {
        reportError(n->line, n->column,
            "No se puede hacer downcasting de '" + exprType.name + "' a '" + n->typeName + "'");
    }

    inferredType = {n->typeName};
}

void TypeChecker::visit(AttributeAccessNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = inferredType;

    VarInfo* attr = symbols.getTypeRegistry().findAttribute(objType.name, n->attr);
    if (!attr) {
        reportError(n->line, n->column, "Tipo '" + objType.name + "' no tiene atributo '" + n->attr + "'");
        inferredType = {"Number"};
        return;
    }

    // Attributes are private: only accessible from the owning type or its subtypes
    if (currentTypeName.empty() || !symbols.getTypeRegistry().isSubtypeOf(currentTypeName, objType.name)) {
        reportError(n->line, n->column,
            "El atributo '" + n->attr + "' es privado al tipo '" + objType.name + "'");
        inferredType = {"Number"};
        return;
    }

    inferredType = attr->type;
}

void TypeChecker::visit(AttributeAssignNode* n) {
    n->object->accept(*this);
    TypeDescriptor objType = inferredType;

    VarInfo* attr = symbols.getTypeRegistry().findAttribute(objType.name, n->attr);
    if (!attr) {
        reportError(n->line, n->column, "Tipo '" + objType.name + "' no tiene atributo '" + n->attr + "'");
        inferredType = {"Number"};
        return;
    }

    // Attributes are private: only accessible from the owning type or its subtypes
    if (currentTypeName.empty() || !symbols.getTypeRegistry().isSubtypeOf(currentTypeName, objType.name)) {
        reportError(n->line, n->column,
            "El atributo '" + n->attr + "' es privado al tipo '" + objType.name + "'");
        inferredType = {"Number"};
        return;
    }

    n->value->accept(*this);
    TypeDescriptor valueType = inferredType;

    if (!symbols.getTypeRegistry().isSubtypeOf(valueType.name, attr->type.name)) {
        reportError(n->line, n->column,
            "Tipo incompatible al asignar '" + n->attr + "': se esperaba " +
            typeToString(attr->type) + " pero se recibio " + typeToString(valueType));
    }

    inferredType = valueType;
}

void TypeChecker::visit(FunctionDefNode* n) {
    std::vector<TypeDescriptor> paramTypes;
    for (auto& param : n->params) {
        TypeDescriptor paramType = param.typeAnnotation.empty()
            ? TypeDescriptor{"Number"}
            : typeReprToDescriptor(param.typeAnnotation);
        paramTypes.push_back(paramType);
    }

    FunctionSymbol func;
    func.name = n->name;
    func.returnType = n->returnTypeAnnotation.empty()
        ? TypeDescriptor{"Number"}
        : typeReprToDescriptor(n->returnTypeAnnotation);
    func.paramTypes = paramTypes;
    symbols.declareFunction(func);

    symbols.enterScope();

    for (size_t i = 0; i < n->params.size(); i++) {
        symbols.declareVar(n->params[i].name, paramTypes[i]);
    }

    n->body->accept(*this);
    TypeDescriptor bodyType = inferredType;

    symbols.exitScope();

    FunctionSymbol* declared = symbols.lookupFunction(n->name);
    if (declared) {
        declared->returnType = bodyType;
    }

    // Validate return type annotation if present
    if (!n->returnTypeAnnotation.empty()) {
        TypeDescriptor retType = typeReprToDescriptor(n->returnTypeAnnotation);
        if (!symbols.getTypeRegistry().isSubtypeOf(bodyType, retType)) {
            reportError(n->line, n->column,
                "Funcion '" + n->name + "' espera retornar " + n->returnTypeAnnotation.toString() +
                " pero el cuerpo retorna " + typeToString(bodyType));
        }
    }
}

void TypeChecker::visit(ProgramNode* n) {
    TypeRegistry& registry = symbols.getTypeRegistry();

    // First pass: register all type names (handles forward references)
    for (auto& type : n->types) {
        TypeInfo info;
        info.name = type->name;
        info.parentName = type->parentName;
        info.isBuiltIn = false;
        registry.registerType(info);
    }

    // Second pass: populate type args (parents before children)
    // First, process types that have their own type args
    for (auto& type : n->types) {
        if (type->typeArgs.empty()) continue;
        TypeInfo* info = registry.getType(type->name);
        if (!info) continue;
        for (auto& arg : type->typeArgs) {
            TypeDescriptor argType = arg.typeAnnotation.empty()
                ? TypeDescriptor{"Number"}
                : typeReprToDescriptor(arg.typeAnnotation);
            info->typeArgTypes.push_back(argType);
        }
    }
    // Then, propagate args to children without their own args
    for (auto& type : n->types) {
        if (!type->typeArgs.empty()) continue;
        TypeInfo* info = registry.getType(type->name);
        if (!info || info->parentName == "Object") continue;
        TypeInfo* parentInfo = registry.getType(info->parentName);
        if (parentInfo) {
            info->typeArgTypes = parentInfo->typeArgTypes;
        }
    }

    // Self-inheritance check (must be before topological sort, which won't visit these types)
    for (auto& type : n->types) {
        if (type->parentName == type->name) {
            reportError(type->line, type->column, "Un tipo no puede heredar de si mismo");
        }
    }

    // Second pass: topological sort (parents before children) and validate
    std::vector<TypeDefNode*> allTypes;
    for (auto& t : n->types) allTypes.push_back(t.get());

    std::unordered_map<std::string, int> inDegree;
    std::unordered_map<std::string, std::vector<TypeDefNode*>> children;
    for (auto* t : allTypes) {
        if (inDegree.find(t->name) == inDegree.end()) inDegree[t->name] = 0;
        if (t->parentName != "Object") {
            // If parent is a built-in type, don't add in-degree (the parent is not in allTypes)
            if (registry.hasType(t->parentName) && registry.getType(t->parentName)->isBuiltIn) {
                // Built-in parent: treat as already processed
            } else {
                inDegree[t->name]++;
                children[t->parentName].push_back(t);
            }
        }
    }

    std::vector<TypeDefNode*> queue;
    for (auto* t : allTypes) {
        if (inDegree[t->name] == 0) queue.push_back(t);
    }

    std::vector<TypeDefNode*> order;
    while (!queue.empty()) {
        auto* t = queue.front(); queue.erase(queue.begin());
        order.push_back(t);
        for (auto* child : children[t->name]) {
            inDegree[child->name]--;
            if (inDegree[child->name] == 0) queue.push_back(child);
        }
    }

    // Detect cycles: if not all types were processed, there's a cycle
    if (order.size() != allTypes.size()) {
        for (auto* t : allTypes) {
            if (inDegree[t->name] > 0) {
                reportError(t->line, t->column,
                    "Ciclo de herencia detectado: '" + t->name + "' participa en una cadena circular");
            }
        }
        // Still process types that were successfully ordered (before the cycle)
    }

    // First pass: register all method signatures from AST (for forward references)
    for (auto* t : order) {
        TypeInfo* info = registry.getType(t->name);
        if (!info) continue;
        for (auto& method : t->methods) {
            MethodSignature sig;
            sig.name = method->name;
            for (auto& p : method->params) {
                TypeDescriptor pt = p.typeAnnotation.empty()
                    ? TypeDescriptor{"Number"}
                    : typeReprToDescriptor(p.typeAnnotation);
                sig.paramTypes.push_back(pt);
            }
            sig.returnType = method->returnTypeAnnotation.empty()
                ? TypeDescriptor{"Number"}
                : typeReprToDescriptor(method->returnTypeAnnotation);
            bool found = false;
            for (auto& m : info->methods) {
                if (m.name == method->name) { found = true; break; }
            }
            if (!found) info->methods.push_back(sig);
        }
    }

    // Register all global function signatures BEFORE visiting type bodies
    // (so type methods can call global functions or other functions defined later)
    for (auto& func : n->functions) {
        if (symbols.lookupFunction(func->name)) {
            reportError(func->line, func->column, "Funcion '" + func->name + "' ya definida");
        }
        std::vector<TypeDescriptor> paramTypes;
        for (auto& param : func->params) {
            paramTypes.push_back(param.typeAnnotation.empty()
                ? TypeDescriptor{"Number"}
                : typeReprToDescriptor(param.typeAnnotation));
        }
        TypeDescriptor retType = func->returnTypeAnnotation.empty()
            ? TypeDescriptor{"Number"}
            : typeReprToDescriptor(func->returnTypeAnnotation);
        symbols.declareFunction({func->name, retType, paramTypes});
    }

    // Second pass: visit types in topological order (validate bodies)
    for (auto* t : order) {
        t->accept(*this);
    }

    for (auto& func : n->functions) {
        func->accept(*this);
    }

    if (n->main) {
        n->main->accept(*this);
    }
}

bool TypeChecker::check(ProgramNode* program) {
    errorMessages.clear();
    if (program) {
        program->accept(*this);
    }
    return errorMessages.empty();
}
