#ifndef SYMBOL_TABLE_HPP
#define SYMBOL_TABLE_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

struct TypeDescriptor {
    std::string name;
    std::vector<TypeDescriptor> typeArgs;

    bool operator==(const TypeDescriptor& other) const {
        if (name != other.name) return false;
        if (typeArgs.size() != other.typeArgs.size()) return false;
        for (size_t i = 0; i < typeArgs.size(); i++) {
            if (!(typeArgs[i] == other.typeArgs[i])) return false;
        }
        return true;
    }
    bool operator!=(const TypeDescriptor& other) const { return !(*this == other); }
};

struct VarInfo {
    std::string name;
    TypeDescriptor type;
};

struct MethodSignature {
    std::string name;
    std::vector<TypeDescriptor> paramTypes;
    TypeDescriptor returnType;
};

struct TypeInfo {
    std::string name;
    std::string parentName;
    bool isBuiltIn;
    std::vector<TypeDescriptor> typeArgTypes;
    std::vector<VarInfo> attributes;
    std::vector<MethodSignature> methods;
};

struct Symbol {
    std::string name;
    TypeDescriptor type;
    int scopeLevel;
};

struct FunctionSymbol {
    std::string name;
    TypeDescriptor returnType;
    std::vector<TypeDescriptor> paramTypes;
};

class TypeRegistry {
public:
    TypeRegistry();

    void registerType(const TypeInfo& info);
    TypeInfo* getType(const std::string& name);
    bool hasType(const std::string& name) const;

    bool isSubtypeOf(const std::string& t1, const std::string& t2) const;
    bool isSubtypeOf(const TypeDescriptor& t1, const TypeDescriptor& t2) const;
    TypeDescriptor getLCA(const TypeDescriptor& t1, const TypeDescriptor& t2) const;

    MethodSignature* findMethod(const std::string& typeName, const std::string& methodName);
    VarInfo* findAttribute(const std::string& typeName, const std::string& attrName);
    bool hasOwnAttribute(const std::string& typeName, const std::string& attrName) const;
    std::vector<std::string> findTypesWithMethod(const std::string& methodName) const;

    const std::unordered_map<std::string, TypeInfo>& allTypes() const { return types; }

private:
    std::unordered_map<std::string, TypeInfo> types;
    bool isSubtypeInternal(const std::string& t1, const std::string& t2) const;
};

class SymbolTable {
public:
    SymbolTable();

    void enterScope();
    void exitScope();
    void declareVar(const std::string& name, TypeDescriptor type);
    void declareFunction(const FunctionSymbol& func);
    Symbol* lookupVar(const std::string& name);
    FunctionSymbol* lookupFunction(const std::string& name);
    bool exists(const std::string& name);
    int currentScopeLevel() const;

    TypeRegistry& getTypeRegistry() { return registry; }

private:
    struct Scope {
        std::unordered_map<std::string, Symbol> vars;
    };
    std::vector<Scope> scopes;
    std::unordered_map<std::string, FunctionSymbol> functions;
    int currentLevel;
    TypeRegistry registry;
};

std::string typeToString(const TypeDescriptor& t);

#endif
