#ifndef VM_HPP
#define VM_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <sstream>

enum class OpCode {
    LOAD_CONST,
    LOAD_STRING,
    ADD, SUB, MUL, DIV, POW, MOD,
    LT, GT, LE, GE, EQ, NE,
    NOT_OP, AND_OP, OR_OP,
    NEGATE,
    PRINT,
    LABEL,
    GOTO,
    IF_GOTO,
    PARAM,
    CALL,
    RETURN,
    HALT,
    ASSIGN,
    ALLOCATE,
    GETATTR,
    SETATTR,
    VCALL,
    IS_OP,
    AS_OP,
    VNEW
};

struct Instruction {
    OpCode op;
    std::string dest;
    std::string arg1;
    std::string arg2;
};

struct Function {
    std::string name;
    std::vector<std::string> params;
    std::vector<std::string> locals;
    std::vector<Instruction> code;
};

struct TypeDesc {
    std::string name;
    std::string parentName;
    std::vector<std::string> attrs;
    std::vector<std::pair<std::string, std::string>> vtable;
};

struct HeapObject {
    std::string typeName;
    std::vector<double> attrs;
    std::vector<std::string> strAttrs;
    std::vector<std::string> handleAttrTypes;
    std::vector<bool> boolAttrs;
};

struct VectorObject {
    std::vector<double> elements;
    std::vector<std::string> stringElements;
    std::vector<std::string> handleTypes;
    std::vector<bool> boolElements;
    std::string elementType = "Number";
    int currentIndex = -1;
};

struct BannerProgram {
    std::vector<std::string> stringPool;
    std::unordered_map<std::string, Function> functions;
    std::unordered_map<std::string, TypeDesc> types;
};

class BannerParser {
public:
    BannerProgram parse(const std::string& source);
    const std::vector<std::string>& errors() const { return errorMessages; }

private:
    std::vector<std::string> errorMessages;
    std::vector<std::string> lines;
    size_t pos = 0;

    std::string trim(const std::string& s);
    std::vector<std::string> splitArgs(const std::string& s);
    void error(const std::string& msg);
    BannerProgram parseProgram();
    void parseDataSection(BannerProgram& prog);
    void parseTypesSection(BannerProgram& prog);
    void parseCodeSection(BannerProgram& prog);
    Function parseFunction();
    Instruction parseInstruction(const std::string& line);
    OpCode parseOpCode(const std::string& op);
};

class VM {
public:
    void load(const BannerProgram& program);
    void run();
    const std::vector<std::string>& output() const { return outputBuffer; }

private:
    BannerProgram program;
    std::vector<std::string> outputBuffer;

    struct Frame {
        std::string functionName;
        std::unordered_map<std::string, double> locals;
        std::unordered_map<std::string, std::string> stringVars;
        std::unordered_map<std::string, bool> boolVars;
        std::unordered_map<std::string, std::string> handleTypes;
        std::vector<double> params;
        std::vector<std::string> paramHandleTypes;
        std::vector<std::string> paramStringValues;
        std::vector<bool> paramBoolFlags;
        int returnPC = 0;
        std::string returnDest;
        std::string returnValueVar;
        std::string returnStringValue;
        bool returnIsString = false;
    };

    struct RangeState {
        double start;
        double end;
        double current;
    };

    std::vector<Frame> callStack;
    int pc = 0;
    std::vector<Instruction>* currentCode = nullptr;
    std::unordered_map<std::string, int> labelMap;
    std::vector<RangeState> rangeObjects;
    std::vector<VectorObject> vectors;
    std::vector<HeapObject> heap;

    double getNumberValue(const std::string& name);
    std::string getStringValue(const std::string& name);
    bool isStringVar(const std::string& name);
    void setNumberValue(const std::string& name, double value);
    void setStringValue(const std::string& name, const std::string& value);
    bool isHandleVar(const std::string& name);
    std::string getHandleType(const std::string& name);
    void setHandleType(const std::string& name, const std::string& typeName);
    bool isBooleanVar(const std::string& name);
    void setBooleanVar(const std::string& name);
    void execute(const Instruction& instr);
    void callFunction(const std::string& name, const std::vector<double>& args, const std::vector<std::string>& argHandleTypes = {}, const std::vector<std::string>& argStringValues = {}, const std::vector<bool>& argBoolFlags = {});
    void returnFromFunction(double value);
    void buildLabelMap();
};

#endif
