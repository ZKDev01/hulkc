#include "semantic/SymbolTable.hpp"
#include <set>

TypeRegistry::TypeRegistry() {
    TypeInfo objectType;
    objectType.name = "Object";
    objectType.parentName = "";
    objectType.isBuiltIn = true;
    types["Object"] = objectType;

    TypeInfo numberType;
    numberType.name = "Number";
    numberType.parentName = "Object";
    numberType.isBuiltIn = true;
    types["Number"] = numberType;

    TypeInfo stringType;
    stringType.name = "String";
    stringType.parentName = "Object";
    stringType.isBuiltIn = true;
    types["String"] = stringType;

    TypeInfo boolType;
    boolType.name = "Boolean";
    boolType.parentName = "Object";
    boolType.isBuiltIn = true;
    types["Boolean"] = boolType;

    TypeInfo vectorType;
    vectorType.name = "Vector";
    vectorType.parentName = "Object";
    vectorType.isBuiltIn = true;
    MethodSignature sizeMethod;
    sizeMethod.name = "size";
    sizeMethod.returnType = {"Number"};
    vectorType.methods.push_back(sizeMethod);
    MethodSignature appendMethod;
    appendMethod.name = "append";
    appendMethod.returnType = {"Number"};
    appendMethod.paramTypes.push_back({"Object"});
    vectorType.methods.push_back(appendMethod);
    types["Vector"] = vectorType;
}

void TypeRegistry::registerType(const TypeInfo& info) {
    types[info.name] = info;
}

TypeInfo* TypeRegistry::getType(const std::string& name) {
    auto it = types.find(name);
    if (it != types.end()) return &it->second;
    return nullptr;
}

bool TypeRegistry::hasType(const std::string& name) const {
    return types.find(name) != types.end();
}

bool TypeRegistry::isSubtypeOf(const std::string& t1, const std::string& t2) const {
    if (t1 == t2) return true;
    if (t2 == "Object") return true;

    TypeInfo* info = nullptr;
    auto it = types.find(t1);
    if (it != types.end()) info = const_cast<TypeInfo*>(&it->second);

    if (!info) return false;

    // Vector is a built-in type that forms subtype relation through its type arg
    if (t1 == "Vector" || t2 == "Vector") {
        return t2 == "Object" || t1 == t2;
    }

    // Built-in types (Number, String, Bool, Vector) only conform to themselves and Object
    if (info->isBuiltIn && t1 != "Object") {
        return t2 == "Object";
    }

    // Walk the parent chain with cycle detection
    std::string current = info->parentName;
    std::set<std::string> visited;
    while (!current.empty()) {
        if (!visited.insert(current).second) break;
        if (current == t2) return true;
        auto parentIt = types.find(current);
        if (parentIt == types.end()) break;
        current = parentIt->second.parentName;
    }
    return false;
}

bool TypeRegistry::isSubtypeInternal(const std::string& t1, const std::string& t2) const {
    return isSubtypeOf(t1, t2);
}

TypeDescriptor TypeRegistry::getLCA(const TypeDescriptor& t1, const TypeDescriptor& t2) const {
    if (t1 == t2) return t1;
    if (isSubtypeOf(t1.name, t2.name)) return t2;
    if (isSubtypeOf(t2.name, t1.name)) return t1;

    // Walk up the chain of t1 until we find an ancestor of t2
    auto it = types.find(t1.name);
    if (it == types.end()) return TypeDescriptor{"Object"};

    std::string current = it->second.parentName;
    std::set<std::string> visited;
    while (!current.empty() && current != "Object") {
        if (!visited.insert(current).second) break;
        if (isSubtypeOf(t2.name, current)) return TypeDescriptor{current};
        auto parentIt = types.find(current);
        if (parentIt == types.end()) break;
        current = parentIt->second.parentName;
    }

    return TypeDescriptor{"Object"};
}

bool TypeRegistry::isSubtypeOf(const TypeDescriptor& t1, const TypeDescriptor& t2) const {
    if (!isSubtypeOf(t1.name, t2.name)) return false;
    if (t1.typeArgs.size() != t2.typeArgs.size()) return t2.name == "Object";
    for (size_t i = 0; i < t1.typeArgs.size(); i++) {
        if (!isSubtypeOf(t1.typeArgs[i], t2.typeArgs[i])) return false;
    }
    return true;
}

MethodSignature* TypeRegistry::findMethod(const std::string& typeName, const std::string& methodName) {
    TypeInfo* info = getType(typeName);
    if (!info) return nullptr;

    // Search in current type
    for (auto& m : info->methods) {
        if (m.name == methodName) return &m;
    }

    // Walk parent chain with cycle detection
    std::string current = info->parentName;
    std::set<std::string> visited;
    while (!current.empty()) {
        if (!visited.insert(current).second) break;
        TypeInfo* parent = getType(current);
        if (!parent) break;
        for (auto& m : parent->methods) {
            if (m.name == methodName) return &m;
        }
        current = parent->parentName;
    }

    return nullptr;
}

bool TypeRegistry::hasOwnAttribute(const std::string& typeName, const std::string& attrName) const {
    auto it = types.find(typeName);
    if (it == types.end()) return false;
    for (auto& a : it->second.attributes) {
        if (a.name == attrName) return true;
    }
    return false;
}

VarInfo* TypeRegistry::findAttribute(const std::string& typeName, const std::string& attrName) {
    TypeInfo* info = getType(typeName);
    if (!info) return nullptr;

    for (auto& a : info->attributes) {
        if (a.name == attrName) return &a;
    }

    // Walk parent chain with cycle detection
    std::string current = info->parentName;
    std::set<std::string> visited;
    while (!current.empty()) {
        if (!visited.insert(current).second) break;
        TypeInfo* parent = getType(current);
        if (!parent) break;
        for (auto& a : parent->attributes) {
            if (a.name == attrName) return &a;
        }
        current = parent->parentName;
    }

    return nullptr;
}

std::vector<std::string> TypeRegistry::findTypesWithMethod(const std::string& methodName) const {
    std::vector<std::string> result;
    for (auto& pair : types) {
        const TypeInfo& info = pair.second;
        for (auto& m : info.methods) {
            if (m.name == methodName) {
                result.push_back(pair.first);
                break;
            }
        }
    }
    return result;
}

SymbolTable::SymbolTable() : currentLevel(0) {
    scopes.push_back(Scope{});
}

void SymbolTable::enterScope() {
    currentLevel++;
    scopes.push_back(Scope{});
}

void SymbolTable::exitScope() {
    if (scopes.size() > 1) {
        scopes.pop_back();
        currentLevel--;
    }
}

void SymbolTable::declareVar(const std::string& name, TypeDescriptor type) {
    scopes.back().vars[name] = {name, type, currentLevel};
}

void SymbolTable::declareFunction(const FunctionSymbol& func) {
    functions[func.name] = func;
}

Symbol* SymbolTable::lookupVar(const std::string& name) {
    for (int i = (int)scopes.size() - 1; i >= 0; i--) {
        auto it = scopes[i].vars.find(name);
        if (it != scopes[i].vars.end()) {
            return &it->second;
        }
    }
    return nullptr;
}

FunctionSymbol* SymbolTable::lookupFunction(const std::string& name) {
    auto it = functions.find(name);
    if (it != functions.end()) {
        return &it->second;
    }
    return nullptr;
}

bool SymbolTable::exists(const std::string& name) {
    return lookupVar(name) != nullptr || lookupFunction(name) != nullptr;
}

int SymbolTable::currentScopeLevel() const {
    return currentLevel;
}

std::string typeToString(const TypeDescriptor& t) {
    if (t.typeArgs.empty()) return t.name;
    std::string s = t.name + "[";
    for (size_t i = 0; i < t.typeArgs.size(); i++) {
        if (i > 0) s += ",";
        s += typeToString(t.typeArgs[i]);
    }
    s += "]";
    return s;
}
