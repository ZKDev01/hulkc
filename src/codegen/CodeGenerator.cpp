#include "codegen/CodeGenerator.hpp"
#include <algorithm>
#include <functional>

std::string CodeGenerator::newTemp() {
    return "t" + std::to_string(tempCounter++);
}

std::string CodeGenerator::newLabel(const std::string& prefix) {
    return prefix + std::to_string(labelCounter++);
}

int CodeGenerator::emitString(const std::string& s) {
    for (int i = 0; i < (int)stringPool.size(); i++) {
        if (stringPool[i] == s) return i;
    }
    stringPool.push_back(s);
    return (int)stringPool.size() - 1;
}

void CodeGenerator::emit(const std::string& line) {
    currentCode += "    " + line + "\n";
}

std::string CodeGenerator::methodFuncName(const std::string& typeName, const std::string& methodName) {
    return "__type_" + typeName + "_" + methodName;
}

CodeGenerator::TypeMeta CodeGenerator::buildTypeMeta(TypeDefNode* node) {
    TypeMeta tm;
    tm.name = node->name;
    tm.parentName = node->parentName;

    if (node->parentName != "Object" && typeMeta.find(node->parentName) != typeMeta.end()) {
        tm.allAttrs = typeMeta[node->parentName].allAttrs;
        tm.attrInitNodes = typeMeta[node->parentName].attrInitNodes;
        tm.numParentAttrs = (int)typeMeta[node->parentName].allAttrs.size();
    }

    // Type args become attributes (constructor parameters)
    for (auto& arg : node->typeArgs) {
        if (std::find(tm.allAttrs.begin(), tm.allAttrs.end(), arg.name) == tm.allAttrs.end()) {
            tm.allAttrs.push_back(arg.name);
            tm.attrInitNodes.push_back(nullptr); // set by constructor
        }
    }

    for (auto& attr : node->attributes) {
        // Skip if already registered as type arg (auto-attribute)
        if (std::find(tm.allAttrs.begin(), tm.allAttrs.end(), attr.name) == tm.allAttrs.end()) {
            tm.allAttrs.push_back(attr.name);
            tm.attrInitNodes.push_back(attr.init.get());
        }
    }

    if (node->parentName != "Object" && typeMeta.find(node->parentName) != typeMeta.end()) {
        tm.vtable = typeMeta[node->parentName].vtable;
    }

    for (auto& method : node->methods) {
        bool found = false;
        for (auto& entry : tm.vtable) {
            if (entry.first == method->name) {
                entry.second = methodFuncName(node->name, method->name);
                found = true;
                break;
            }
        }
        if (!found) {
            tm.vtable.push_back({method->name, methodFuncName(node->name, method->name)});
        }
    }

    return tm;
}

std::string CodeGenerator::generate(ProgramNode* program) {
    out.str("");
    stringPool.clear();
    tempCounter = 0;
    labelCounter = 0;
    functionQueue.clear();
    currentCode = "";
    typeMeta.clear();
    orderedTypeNames.clear();

    // First, register all type names
    typeByName.clear();
    for (auto& type : program->types) {
        typeByName[type->name] = type.get();
    }

    // Topological sort: parents before children
    std::vector<TypeDefNode*> sorted;
    std::unordered_set<std::string> visited;
    std::function<bool(const std::string&)> visitType = [&](const std::string& name) -> bool {
        if (visited.find(name) != visited.end()) return true;
        visited.insert(name);
        auto it = typeByName.find(name);
        if (it == typeByName.end()) return false;
        TypeDefNode* node = it->second;
        if (node->parentName != "Object") {
            visitType(node->parentName);
        }
        sorted.push_back(node);
        return true;
    };
    for (auto& type : program->types) {
        visitType(type->name);
    }

    // Build type metadata in topological order
    for (auto* type : sorted) {
        orderedTypeNames.push_back(type->name);
        typeMeta[type->name] = buildTypeMeta(type);
    }

    for (auto& func : program->functions) {
        func->accept(*this);
    }

    for (auto* type : sorted) {
        type->accept(*this);
    }

    tempCounter = 0;
    labelCounter = 0;
    currentCode = "";
    declaredVars.clear();
    currentTypeName = "";

    if (program->main) {
        program->main->accept(*this);
    }
    std::string mainCode = currentCode;
    mainCode += "    RETURN 0\n";

    if (!orderedTypeNames.empty()) {
        out << ".TYPES\n";
        for (auto& tn : orderedTypeNames) {
            auto& tm = typeMeta[tn];
            out << "type " << tm.name << " inherits " << tm.parentName << ": ";
            for (size_t i = 0; i < tm.allAttrs.size(); i++) {
                if (i > 0) out << ",";
                out << tm.allAttrs[i];
            }
            out << " : ";
            for (size_t i = 0; i < tm.vtable.size(); i++) {
                if (i > 0) out << ",";
                out << tm.vtable[i].first << "=" << tm.vtable[i].second;
            }
            out << "\n";
        }
        out << "\n";
    }

    out << ".DATA\n";
    for (size_t i = 0; i < stringPool.size(); i++) {
        out << "    s" << i << ": \"" << stringPool[i] << "\"\n";
    }

    out << "\n.CODE\n";

    for (auto& fq : functionQueue) {
        out << "\nfunction " << fq.name << "(";
        for (size_t i = 0; i < fq.params.size(); i++) {
            if (i > 0) out << ", ";
            out << fq.params[i];
        }
        out << ") {\n";

        if (!fq.locals.empty()) {
            out << "    LOCAL ";
            for (size_t i = 0; i < fq.locals.size(); i++) {
                if (i > 0) out << ", ";
                out << fq.locals[i];
            }
            out << "\n";
        }

        out << fq.code;
        out << "}\n";
    }

    out << "\nfunction entry {\n";
    out << mainCode;
    out << "}\n";

    return out.str();
}

void CodeGenerator::visit(MethodDefNode* n) {
    std::string savedCode = currentCode;
    int savedTemp = tempCounter;
    int savedLabel = labelCounter;
    std::string savedMethodName = currentMethodName;
    currentCode = "";
    declaredVars.clear();
    tempCounter = 0;
    labelCounter = 0;

    declaredVars.insert("self");
    for (auto& p : n->params) {
        if (p.name == "self") continue;
        declaredVars.insert(p.name);
    }

    currentMethodName = n->name;
    n->body->accept(*this);
    currentMethodName = savedMethodName;

    std::string returnTemp = resultVar;
    currentCode += "    RETURN " + returnTemp + "\n";

    FuncInfo info;
    info.name = methodFuncName(currentTypeName, n->name);
    info.params.push_back("self");
    for (auto& p : n->params) {
        if (p.name == "self") continue;
        info.params.push_back(p.name);
    }
    info.code = currentCode;

    for (int i = 0; i < tempCounter; i++) {
        info.locals.push_back("t" + std::to_string(i));
    }

    functionQueue.push_back(info);

    tempCounter = savedTemp;
    labelCounter = savedLabel;
    currentCode = savedCode;
}

void CodeGenerator::visit(TypeDefNode* n) {
    std::string savedTypeName = currentTypeName;
    currentTypeName = n->name;

    for (auto& method : n->methods) {
        method->accept(*this);
    }

    currentTypeName = savedTypeName;
}

void CodeGenerator::visit(NewNode* n) {
    std::vector<std::string> argVars;
    for (auto& arg : n->args) {
        arg->accept(*this);
        argVars.push_back(resultVar);
    }

    std::string obj = newTemp();
    emit(obj + " = ALLOCATE " + n->typeName);

    auto it = typeMeta.find(n->typeName);
    if (it == typeMeta.end()) { resultVar = obj; return; }

    // Recursively initialize type and its ancestors
    std::function<void(const std::string&, const std::vector<std::string>&)> initType;
    initType = [&](const std::string& typeName, const std::vector<std::string>& args) {
        auto tdIt = typeByName.find(typeName);
        if (tdIt == typeByName.end()) return;

        TypeDefNode* td = tdIt->second;

        // Save own constructor params as local variables
        for (size_t i = 0; i < args.size() && i < td->typeArgs.size(); i++) {
            emit(td->typeArgs[i].name + " = " + args[i]);
            declaredVars.insert(td->typeArgs[i].name);
        }

        // Process parent type if any
        if (td->parentName != "Object" && !td->parentArgs.empty()) {
            std::vector<std::string> parentArgVars;
            for (auto& pa : td->parentArgs) {
                pa->accept(*this);
                parentArgVars.push_back(resultVar);
            }
            initType(td->parentName, parentArgVars);
        }

        // Process own attribute init nodes
        auto metaIt = typeMeta.find(typeName);
        if (metaIt == typeMeta.end()) return;

        auto& allAttrs = metaIt->second.allAttrs;
        auto& initNodes = metaIt->second.attrInitNodes;
        int startIdx = metaIt->second.numParentAttrs;

        for (int i = startIdx; i < (int)allAttrs.size(); i++) {
            ASTNode* initNode = initNodes[i];
            if (initNode) {
                initNode->accept(*this);
                emit("SETATTR " + obj + " " + allAttrs[i] + " " + resultVar);
            } else {
                // Type arg (constructor parameter) - SETATTR from local var
                emit("SETATTR " + obj + " " + allAttrs[i] + " " + allAttrs[i]);
            }
        }
    };

    initType(n->typeName, argVars);
    resultVar = obj;
}

void CodeGenerator::visit(IsNode* n) {
    n->expr->accept(*this);
    std::string t = newTemp();
    emit(t + " = " + resultVar + " IS " + n->typeName);
    resultVar = t;
}

void CodeGenerator::visit(NewArrayNode* n) {
    std::string vec = newTemp();
    emit(vec + " = VNEW");

    n->size->accept(*this);
    std::string sizeVar = resultVar;

    std::string Linit = newLabel("arr_init");
    std::string Lbody = newLabel("arr_body");
    std::string Lend = newLabel("arr_end");

    std::string iVar = newTemp();
    emit(iVar + " = 0");
    emit("LABEL " + Linit);
    std::string cond = newTemp();
    emit(cond + " = " + iVar + " < " + sizeVar);
    emit("IF " + cond + " GOTO " + Lbody);
    emit("GOTO " + Lend);

    emit("LABEL " + Lbody);
    if (n->initExpr) {
        emit(n->initVar + " = " + iVar);
        declaredVars.insert(n->initVar);
        n->initExpr->accept(*this);
        emit("PARAM " + resultVar);
    } else {
        emit("PARAM 0");
    }
    std::string ret = newTemp();
    emit(ret + " = VCALL " + vec + " append");

    std::string next = newTemp();
    emit(next + " = " + iVar + " + 1");
    emit(iVar + " = " + next);
    emit("GOTO " + Linit);

    emit("LABEL " + Lend);
    resultVar = vec;
}

void CodeGenerator::visit(AsNode* n) {
    n->expr->accept(*this);
    std::string t = newTemp();
    emit(t + " = " + resultVar + " AS " + n->typeName);
    resultVar = t;
}

void CodeGenerator::visit(AttributeAccessNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    std::string t = newTemp();
    emit(t + " = GETATTR " + obj + " " + n->attr);
    resultVar = t;
}

void CodeGenerator::visit(AttributeAssignNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    n->value->accept(*this);
    std::string val = resultVar;
    emit("SETATTR " + obj + " " + n->attr + " " + val);
    resultVar = val;
}

void CodeGenerator::visit(NumberLiteralNode* n) {
    std::string t = newTemp();
    if (n->value == (int)n->value) {
        emit(t + " = " + std::to_string((int)n->value));
    } else {
        emit(t + " = " + std::to_string(n->value));
    }
    resultVar = t;
}

void CodeGenerator::visit(StringLiteralNode* n) {
    int idx = emitString(n->value);
    std::string t = newTemp();
    emit(t + " = LOAD s" + std::to_string(idx));
    resultVar = t;
}

void CodeGenerator::visit(BoolLiteralNode* n) {
    std::string t = newTemp();
    emit(t + " = " + (n->value ? "true" : "false"));
    resultVar = t;
}

void CodeGenerator::visit(NullLiteralNode* n) {
    std::string t = newTemp();
    emit(t + " = 0");
    resultVar = t;
}

void CodeGenerator::visit(VectorLiteralNode* n) {
    std::string vec = newTemp();
    emit(vec + " = VNEW");

    if (n->isComprehension) {
        std::string loopStart = newLabel("comp_start");
        std::string loopBody = newLabel("comp_body");
        std::string loopEnd = newLabel("comp_end");
        std::string appendRet = newTemp();

        if (auto* fc = dynamic_cast<FunctionCallNode*>(n->comprehensionIterable.get())) {
            if (fc->name == "range" && fc->args.size() == 2) {
                fc->args[0]->accept(*this);
                std::string rangeStart = resultVar;
                fc->args[1]->accept(*this);
                std::string rangeEnd = resultVar;

                std::string iterCurr = newTemp();
                emit(iterCurr + " = " + rangeStart + " - 1");

                emit("LABEL " + loopStart);
                emit(iterCurr + " = " + iterCurr + " + 1");
                std::string cond = newTemp();
                emit(cond + " = " + iterCurr + " < " + rangeEnd);
                emit("IF " + cond + " GOTO " + loopBody);
                emit("GOTO " + loopEnd);

                emit("LABEL " + loopBody);
                emit(n->comprehensionVar + " = " + iterCurr);
                declaredVars.insert(n->comprehensionVar);

                n->comprehensionExpr->accept(*this);
                emit("PARAM " + resultVar);
                emit(appendRet + " = VCALL " + vec + " append");
                emit("GOTO " + loopStart);

                emit("LABEL " + loopEnd);
                resultVar = vec;
                return;
            }
        }

        // Fallback: use vector iteration
        n->comprehensionIterable->accept(*this);
        std::string iterObj = resultVar;

        emit("LABEL " + loopStart);
        emit("PARAM " + iterObj);
        std::string hasNext = newTemp();
        emit(hasNext + " = CALL vector_next");
        emit("IF " + hasNext + " GOTO " + loopBody);
        emit("GOTO " + loopEnd);

        emit("LABEL " + loopBody);
        emit("PARAM " + iterObj);
        std::string currentVal = newTemp();
        emit(currentVal + " = CALL vector_current");
        emit(n->comprehensionVar + " = " + currentVal);
        declaredVars.insert(n->comprehensionVar);

        n->comprehensionExpr->accept(*this);
        emit("PARAM " + resultVar);
        emit(appendRet + " = VCALL " + vec + " append");
        emit("GOTO " + loopStart);

        emit("LABEL " + loopEnd);
    } else {
        std::string appendRet = newTemp();
        for (auto& elem : n->elements) {
            elem->accept(*this);
            emit("PARAM " + resultVar);
            emit(appendRet + " = VCALL " + vec + " append");
        }
    }

    resultVar = vec;
}

void CodeGenerator::visit(IndexAccessNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    n->index->accept(*this);
    std::string idx = resultVar;

    std::string t = newTemp();
    emit("PARAM " + obj);
    emit("PARAM " + idx);
    emit(t + " = CALL vector_get");
    resultVar = t;
}

void CodeGenerator::visit(IndexAssignNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    n->index->accept(*this);
    std::string idx = resultVar;
    n->value->accept(*this);
    std::string val = resultVar;

    emit("PARAM " + obj);
    emit("PARAM " + idx);
    emit("PARAM " + val);
    emit("CALL vector_set");
    resultVar = val;
}

void CodeGenerator::visit(VariableNode* n) {
    // Inside a type method: bare attribute names must become GETATTR self.<name>
    if (!currentTypeName.empty() && n->name != "self" && n->name != "base"
        && typeMeta.find(currentTypeName) != typeMeta.end()) {
        auto& attrs = typeMeta[currentTypeName].allAttrs;
        if (std::find(attrs.begin(), attrs.end(), n->name) != attrs.end()
            && declaredVars.find(n->name) == declaredVars.end()) {
            std::string t = newTemp();
            emit(t + " = GETATTR self " + n->name);
            resultVar = t;
            return;
        }
    }
    resultVar = n->name;
}

void CodeGenerator::visit(BinaryOpNode* n) {
    n->left->accept(*this);
    std::string left = resultVar;

    n->right->accept(*this);
    std::string right = resultVar;

    std::string t = newTemp();

    if (n->op == "+") {
        emit(t + " = " + left + " + " + right);
    } else if (n->op == "-") {
        emit(t + " = " + left + " - " + right);
    } else if (n->op == "*") {
        emit(t + " = " + left + " * " + right);
    } else if (n->op == "/") {
        emit(t + " = " + left + " / " + right);
    } else if (n->op == "%") {
        emit(t + " = " + left + " % " + right);
    } else if (n->op == "^") {
        emit(t + " = " + left + " ^ " + right);
    } else if (n->op == "<") {
        emit(t + " = " + left + " < " + right);
    } else if (n->op == ">") {
        emit(t + " = " + left + " > " + right);
    } else if (n->op == "<=") {
        emit(t + " = " + left + " <= " + right);
    } else if (n->op == ">=") {
        emit(t + " = " + left + " >= " + right);
    } else if (n->op == "==") {
        emit(t + " = " + left + " == " + right);
    } else if (n->op == "!=") {
        emit(t + " = " + left + " != " + right);
    } else if (n->op == "@") {
        emit(t + " = " + left + " & " + right);
    } else if (n->op == "@@") {
        std::string space = newTemp();
        emit(space + " = \" \"");
        std::string t1 = newTemp();
        emit(t1 + " = " + left + " & " + space);
        emit(t + " = " + t1 + " & " + right);
    } else if (n->op == "&") {
        emit(t + " = " + left + " & " + right);
    } else if (n->op == "|") {
        emit(t + " = " + left + " | " + right);
    }

    resultVar = t;
}

void CodeGenerator::visit(UnaryOpNode* n) {
    n->operand->accept(*this);
    std::string operand = resultVar;
    std::string t = newTemp();

    if (n->op == "!") {
        emit(t + " = !" + operand);
    } else if (n->op == "-") {
        emit(t + " = -" + operand);
    }

    resultVar = t;
}

void CodeGenerator::visit(LetNode* n) {
    struct SavedVar { std::string name; std::string temp; };
    std::vector<SavedVar> savedVars;

    for (auto& var : n->vars) {
        var.init->accept(*this);
        if (declaredVars.find(var.name) != declaredVars.end()) {
            std::string t = newTemp();
            emit(t + " = " + var.name);
            savedVars.push_back({var.name, t});
        }
        emit(var.name + " = " + resultVar);
        declaredVars.insert(var.name);
    }

    n->body->accept(*this);

    for (auto it = savedVars.rbegin(); it != savedVars.rend(); ++it) {
        emit(it->name + " = " + it->temp);
    }
}

void CodeGenerator::visit(IfNode* n) {
    std::string Lthen = newLabel("then");
    std::string Lelse = newLabel("else");
    std::string Lend = newLabel("end");

    n->cond->accept(*this);
    std::string cond = resultVar;

    std::string result = newTemp();

    emit("IF " + cond + " GOTO " + Lthen);
    emit("GOTO " + Lelse);
    emit("LABEL " + Lthen);

    n->thenExpr->accept(*this);
    emit(result + " = " + resultVar);
    emit("GOTO " + Lend);

    emit("LABEL " + Lelse);
    n->elseExpr->accept(*this);
    emit(result + " = " + resultVar);

    emit("LABEL " + Lend);
    resultVar = result;
}

void CodeGenerator::visit(WhileNode* n) {
    std::string Lstart = newLabel("while_start");
    std::string Lbody = newLabel("while_body");
    std::string Lend = newLabel("while_end");

    std::string result = newTemp();

    emit("LABEL " + Lstart);

    n->cond->accept(*this);
    std::string cond = resultVar;

    emit("IF " + cond + " GOTO " + Lbody);
    emit("GOTO " + Lend);

    emit("LABEL " + Lbody);
    n->body->accept(*this);
    emit(result + " = " + resultVar);
    emit("GOTO " + Lstart);

    emit("LABEL " + Lend);
    resultVar = result;
}

void CodeGenerator::visit(ForNode* n) {
    std::string Lstart = newLabel("for_start");
    std::string Lbody = newLabel("for_body");
    std::string Lend = newLabel("for_end");
    std::string result = newTemp();

    if (auto* fc = dynamic_cast<FunctionCallNode*>(n->iterable.get())) {
        if (fc->name == "range" && fc->args.size() == 2) {
            fc->args[0]->accept(*this);
            std::string rangeStart = resultVar;
            fc->args[1]->accept(*this);
            std::string rangeEnd = resultVar;

            std::string iterCurr = newTemp();
            emit(iterCurr + " = " + rangeStart + " - 1");

            emit("LABEL " + Lstart);
            emit(iterCurr + " = " + iterCurr + " + 1");
            std::string cond = newTemp();
            emit(cond + " = " + iterCurr + " < " + rangeEnd);
            emit("IF " + cond + " GOTO " + Lbody);
            emit("GOTO " + Lend);

            emit("LABEL " + Lbody);
            emit(n->varName + " = " + iterCurr);
            declaredVars.insert(n->varName);

            n->body->accept(*this);
            emit(result + " = " + resultVar);
            emit("GOTO " + Lstart);

            emit("LABEL " + Lend);
            resultVar = result;
            return;
        }
    }

    // Fallback: use vector_next / vector_current for vectors
    n->iterable->accept(*this);
    std::string iterObj = resultVar;

    emit("LABEL " + Lstart);
    emit("PARAM " + iterObj);
    std::string hasNext = newTemp();
    emit(hasNext + " = CALL vector_next");
    emit("IF " + hasNext + " GOTO " + Lbody);
    emit("GOTO " + Lend);

    emit("LABEL " + Lbody);
    emit("PARAM " + iterObj);
    std::string currentVal = newTemp();
    emit(currentVal + " = CALL vector_current");
    emit(n->varName + " = " + currentVal);
    declaredVars.insert(n->varName);

    n->body->accept(*this);
    emit(result + " = " + resultVar);
    emit("GOTO " + Lstart);

    emit("LABEL " + Lend);
    resultVar = result;
}

void CodeGenerator::visit(BlockNode* n) {
    for (auto& expr : n->exprs) {
        expr->accept(*this);
    }
}

void CodeGenerator::visit(AssignmentNode* n) {
    n->value->accept(*this);
    emit(n->name + " = " + resultVar);
    declaredVars.insert(n->name);
    resultVar = n->name;
}

void CodeGenerator::visit(PrintNode* n) {
    n->expr->accept(*this);
    emit("PRINT " + resultVar);
    resultVar = "0";
}

void CodeGenerator::visit(FunctionCallNode* n) {
    if (n->name == "base") {
        std::vector<std::string> argVars;
        for (auto& arg : n->args) {
            arg->accept(*this);
            argVars.push_back(resultVar);
        }

        std::string t = newTemp();
        if (!currentTypeName.empty() && typeMeta.find(currentTypeName) != typeMeta.end()) {
            std::string baseType = typeMeta[currentTypeName].parentName;
            if (baseType != "Object") {
                emit("PARAM self");
                for (auto& a : argVars) {
                    emit("PARAM " + a);
                }
                emit(t + " = CALL " + methodFuncName(baseType, currentMethodName));
                resultVar = t;
                return;
            }
        }
        // fallback: regular call
        if (!argVars.empty()) {
            emit("PARAM " + argVars[0]);
            for (size_t i = 1; i < argVars.size(); i++) {
                emit("PARAM " + argVars[i]);
            }
        }
        emit(t + " = CALL " + n->name);
        resultVar = t;
        return;
    }

    std::vector<std::string> argVars;
    for (auto& arg : n->args) {
        arg->accept(*this);
        argVars.push_back(resultVar);
    }

    std::string t = newTemp();
    if (!argVars.empty()) {
        emit("PARAM " + argVars[0]);
        for (size_t i = 1; i < argVars.size(); i++) {
            emit("PARAM " + argVars[i]);
        }
    }
    emit(t + " = CALL " + n->name);
    resultVar = t;
}

void CodeGenerator::visit(MethodCallNode* n) {
    n->object->accept(*this);
    std::string objVar = resultVar;

    std::vector<std::string> argVars;
    for (auto& arg : n->args) {
        arg->accept(*this);
        argVars.push_back(resultVar);
    }

    std::string t = newTemp();

    bool isBaseCall = false;
    if (auto* var = dynamic_cast<VariableNode*>(n->object.get())) {
        if (var->name == "base") isBaseCall = true;
    }

    if (isBaseCall && !currentTypeName.empty() && typeMeta.find(currentTypeName) != typeMeta.end()) {
        std::string baseType = typeMeta[currentTypeName].parentName;
        if (baseType != "Object") {
            emit("PARAM self");
            for (auto& a : argVars) {
                emit("PARAM " + a);
            }
            emit(t + " = CALL " + methodFuncName(baseType, n->method));
            resultVar = t;
            return;
        }
    }

    for (auto& a : argVars) {
        emit("PARAM " + a);
    }
    emit(t + " = VCALL " + objVar + " " + n->method);
    resultVar = t;
}

void CodeGenerator::visit(FunctionDefNode* n) {
    int savedTemp = tempCounter;
    int savedLabel = labelCounter;
    std::string savedCode = currentCode;
    tempCounter = 0;
    labelCounter = 0;
    currentCode = "";
    declaredVars.clear();

    for (auto& p : n->params) {
        declaredVars.insert(p.name);
    }

    n->body->accept(*this);

    std::string returnTemp = resultVar;
    currentCode += "    RETURN " + returnTemp + "\n";

    FuncInfo info;
    info.name = n->name;
    for (auto& p : n->params) {
        info.params.push_back(p.name);
    }
    info.code = currentCode;

    for (int i = 0; i < tempCounter; i++) {
        info.locals.push_back("t" + std::to_string(i));
    }

    functionQueue.push_back(info);

    tempCounter = savedTemp;
    labelCounter = savedLabel;
    currentCode = savedCode;
}

void CodeGenerator::visit(ProgramNode* n) {
    for (auto& func : n->functions) {
        func->accept(*this);
    }
}
