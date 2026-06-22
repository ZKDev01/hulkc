#include "vm/VM.hpp"
#include <algorithm>
#include <iostream>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <random>

std::string BannerParser::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::vector<std::string> BannerParser::splitArgs(const std::string& s) {
    std::vector<std::string> args;
    std::string current;
    int parenDepth = 0;
    for (char c : s) {
        if (c == '(') parenDepth++;
        else if (c == ')') parenDepth--;
        if (c == ',' && parenDepth == 0) {
            args.push_back(trim(current));
            current = "";
        } else {
            current += c;
        }
    }
    if (!trim(current).empty()) {
        args.push_back(trim(current));
    }
    return args;
}

void BannerParser::error(const std::string& msg) {
    errorMessages.push_back("Error en linea " + std::to_string(pos) + ": " + msg);
}

OpCode BannerParser::parseOpCode(const std::string& op) {
    if (op == "+") return OpCode::ADD;
    if (op == "-") return OpCode::SUB;
    if (op == "*") return OpCode::MUL;
    if (op == "/") return OpCode::DIV;
    if (op == "^") return OpCode::POW;
    if (op == "%") return OpCode::MOD;
    if (op == "<") return OpCode::LT;
    if (op == ">") return OpCode::GT;
    if (op == "<=") return OpCode::LE;
    if (op == ">=") return OpCode::GE;
    if (op == "==") return OpCode::EQ;
    if (op == "!=") return OpCode::NE;
    if (op == "!") return OpCode::NOT_OP;
    if (op == "&") return OpCode::AND_OP;
    if (op == "|") return OpCode::OR_OP;
    if (op == "LOAD") return OpCode::LOAD_STRING;
    if (op == "PRINT") return OpCode::PRINT;
    if (op == "LABEL") return OpCode::LABEL;
    if (op == "GOTO") return OpCode::GOTO;
    if (op == "IF") return OpCode::IF_GOTO;
    if (op == "PARAM") return OpCode::PARAM;
    if (op == "CALL") return OpCode::CALL;
    if (op == "RETURN") return OpCode::RETURN;
    if (op == "HALT") return OpCode::HALT;
    if (op == "ALLOCATE") return OpCode::ALLOCATE;
    if (op == "GETATTR") return OpCode::GETATTR;
    if (op == "SETATTR") return OpCode::SETATTR;
    if (op == "VCALL") return OpCode::VCALL;
    if (op == "IS") return OpCode::IS_OP;
    if (op == "AS") return OpCode::AS_OP;
    return OpCode::ASSIGN;
}

Instruction BannerParser::parseInstruction(const std::string& line) {
    Instruction instr;
    std::string trimmed = trim(line);

    if (trimmed.find("PRINT ") == 0) {
        instr.op = OpCode::PRINT;
        instr.arg1 = trim(trimmed.substr(6));
        return instr;
    }

    if (trimmed.find("LABEL ") == 0) {
        instr.op = OpCode::LABEL;
        instr.dest = trim(trimmed.substr(6));
        return instr;
    }

    if (trimmed.find("GOTO ") == 0) {
        instr.op = OpCode::GOTO;
        instr.dest = trim(trimmed.substr(5));
        return instr;
    }

    if (trimmed.find("IF ") == 0 && trimmed.find("GOTO") != std::string::npos) {
        instr.op = OpCode::IF_GOTO;
        size_t gotoPos = trimmed.find("GOTO");
        instr.arg1 = trim(trimmed.substr(3, gotoPos - 3));
        instr.dest = trim(trimmed.substr(gotoPos + 4));
        return instr;
    }

    if (trimmed.find("PARAM ") == 0) {
        instr.op = OpCode::PARAM;
        instr.arg1 = trim(trimmed.substr(6));
        return instr;
    }

    if (trimmed.find("CALL ") == 0) {
        instr.op = OpCode::CALL;
        size_t parenPos = trimmed.find('(');
        if (parenPos != std::string::npos) {
            size_t closeParen = trimmed.find(')');
            std::string argsStr = trimmed.substr(parenPos + 1, closeParen - parenPos - 1);
            instr.arg1 = trim(trimmed.substr(5, parenPos - 5));
            instr.arg2 = argsStr;
        } else {
            instr.arg1 = trim(trimmed.substr(5));
        }
        return instr;
    }

    if (trimmed.find("RETURN ") == 0) {
        instr.op = OpCode::RETURN;
        instr.arg1 = trim(trimmed.substr(7));
        return instr;
    }

    size_t eqPos = trimmed.find('=');
    if (eqPos != std::string::npos) {
        instr.dest = trim(trimmed.substr(0, eqPos));

        std::string rhs = trim(trimmed.substr(eqPos + 1));

        if (rhs.find("VNEW") == 0) {
            instr.op = OpCode::VNEW;
            return instr;
        }

        if (rhs.find("CALL ") == 0) {
            instr.op = OpCode::CALL;
            instr.arg1 = trim(rhs.substr(5));
            return instr;
        }

        if (rhs.find("ALLOCATE ") == 0) {
            instr.op = OpCode::ALLOCATE;
            instr.arg1 = trim(rhs.substr(9));
            return instr;
        }

        if (rhs.find("GETATTR ") == 0) {
            instr.op = OpCode::GETATTR;
            size_t space2 = rhs.find(' ', 8);
            if (space2 != std::string::npos) {
                instr.arg1 = trim(rhs.substr(8, space2 - 8));
                instr.arg2 = trim(rhs.substr(space2 + 1));
            }
            return instr;
        }

        if (rhs.find("VCALL ") == 0) {
            instr.op = OpCode::VCALL;
            size_t space2 = rhs.find(' ', 6);
            if (space2 != std::string::npos) {
                instr.arg1 = trim(rhs.substr(6, space2 - 6));
                instr.arg2 = trim(rhs.substr(space2 + 1));
            }
            return instr;
        }

        size_t opPos = std::string::npos;
        std::string opStr;

        size_t isPos = rhs.find(" IS ");
        size_t asPos = rhs.find(" AS ");
        if (isPos != std::string::npos && (opPos == std::string::npos || isPos < opPos)) {
            opPos = isPos + 1;
            opStr = "IS";
        }
        if (asPos != std::string::npos && (opPos == std::string::npos || asPos < opPos)) {
            opPos = asPos + 1;
            opStr = "AS";
        }

        if (opPos == std::string::npos) {
            std::vector<std::string> twoCharOps = {"<=", ">=", "==", "!="};
            for (auto& op : twoCharOps) {
                size_t p = rhs.find(op);
                if (p != std::string::npos && (opPos == std::string::npos || p < opPos)) {
                    opPos = p;
                    opStr = op;
                }
            }
        }

        if (opPos == std::string::npos) {
            std::vector<std::string> oneCharOps = {"+", "-", "*", "/", "^", "%", "<", ">", "&", "|"};
            for (auto& op : oneCharOps) {
                size_t p = rhs.find(op);
                if (p != std::string::npos && (opPos == std::string::npos || p < opPos)) {
                    opPos = p;
                    opStr = op;
                }
            }
        }

        if (opPos != std::string::npos) {
            instr.op = parseOpCode(opStr);
            instr.arg1 = trim(rhs.substr(0, opPos));
            instr.arg2 = trim(rhs.substr(opPos + opStr.length()));
        } else if (rhs.find("LOAD ") == 0) {
            instr.op = OpCode::LOAD_STRING;
            instr.arg1 = trim(rhs.substr(5));
        } else if (rhs.find("!") == 0) {
            instr.op = OpCode::NOT_OP;
            instr.arg1 = trim(rhs.substr(1));
        } else {
            instr.op = OpCode::ASSIGN;
            instr.arg1 = rhs;
        }
    }

    if (trimmed.find("SETATTR ") == 0) {
        instr.op = OpCode::SETATTR;
        std::string rest = trim(trimmed.substr(8));
        size_t space1 = rest.find(' ');
        size_t space2 = std::string::npos;
        if (space1 != std::string::npos) {
            instr.arg1 = trim(rest.substr(0, space1));
            std::string rest2 = trim(rest.substr(space1 + 1));
            space2 = rest2.find(' ');
            if (space2 != std::string::npos) {
                instr.arg2 = trim(rest2.substr(0, space2));
                instr.dest = trim(rest2.substr(space2 + 1));
            }
        }
        return instr;
    }

    return instr;
}

Function BannerParser::parseFunction() {
    Function func;
    std::string line = trim(lines[pos]);

    size_t parenOpen = line.find('(');
    size_t braceOpen = line.find('{');

    if (parenOpen != std::string::npos) {
        func.name = trim(line.substr(9, parenOpen - 9));
        size_t parenClose = line.find(')');
        if (parenClose != std::string::npos) {
            std::string paramsStr = line.substr(parenOpen + 1, parenClose - parenOpen - 1);
            func.params = splitArgs(paramsStr);
        }
    } else {
        size_t endPos = braceOpen != std::string::npos ? braceOpen : line.size();
        func.name = trim(line.substr(9, endPos - 9));
    }

    pos++;

    while (pos < lines.size()) {
        line = trim(lines[pos]);
        if (line == "}") {
            pos++;
            break;
        }
        if (line.find("LOCAL ") == 0) {
            std::string localsStr = line.substr(6);
            func.locals = splitArgs(localsStr);
            pos++;
            continue;
        }
        func.code.push_back(parseInstruction(line));
        pos++;
    }

    return func;
}

void BannerParser::parseDataSection(BannerProgram& prog) {
    pos++;
    while (pos < lines.size()) {
        std::string line = trim(lines[pos]);
        if (line.empty() || line.find(".CODE") == 0) break;

        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string value = trim(line.substr(colonPos + 1));
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }
            prog.stringPool.push_back(value);
        }
        pos++;
    }
}

void BannerParser::parseTypesSection(BannerProgram& prog) {
    pos++;
    while (pos < lines.size()) {
        std::string line = trim(lines[pos]);
        if (line.empty() || line.find(".CODE") == 0) break;

        if (line.find("type ") == 0) {
            std::string rest = line.substr(5);
            size_t inheritsPos = rest.find(" inherits ");
            TypeDesc td;
            if (inheritsPos != std::string::npos) {
                td.name = trim(rest.substr(0, inheritsPos));
                std::string after = trim(rest.substr(inheritsPos + 10));
                size_t colonPos = after.find(':');
                if (colonPos != std::string::npos) {
                    td.parentName = trim(after.substr(0, colonPos));
                    std::string attrsAndMethods = trim(after.substr(colonPos + 1));
                    size_t secondColon = attrsAndMethods.find(':');
                    if (secondColon != std::string::npos) {
                        std::string attrsStr = trim(attrsAndMethods.substr(0, secondColon));
                        std::string methodsStr = trim(attrsAndMethods.substr(secondColon + 1));
                        if (!attrsStr.empty()) {
                            td.attrs = splitArgs(attrsStr);
                        }
                        if (!methodsStr.empty()) {
                            auto pairs = splitArgs(methodsStr);
                            for (auto& p : pairs) {
                                size_t eqPos = p.find('=');
                                if (eqPos != std::string::npos) {
                                    td.vtable.push_back({
                                        trim(p.substr(0, eqPos)),
                                        trim(p.substr(eqPos + 1))
                                    });
                                }
                            }
                        }
                    }
                }
            }
            prog.types[td.name] = td;
        }
        pos++;
    }
}

void BannerParser::parseCodeSection(BannerProgram& prog) {
    pos++;
    while (pos < lines.size()) {
        std::string line = trim(lines[pos]);
        if (line.find("function ") == 0) {
            Function func = parseFunction();
            prog.functions[func.name] = func;
        } else {
            pos++;
        }
    }
}

BannerProgram BannerParser::parse(const std::string& source) {
    errorMessages.clear();
    pos = 0;
    lines.clear();

    std::istringstream iss(source);
    std::string line;
    while (std::getline(iss, line)) {
        lines.push_back(line);
    }

    return parseProgram();
}

BannerProgram BannerParser::parseProgram() {
    BannerProgram prog;

    while (pos < lines.size()) {
        std::string line = trim(lines[pos]);
        if (line.find(".DATA") == 0) {
            parseDataSection(prog);
        } else if (line.find(".TYPES") == 0) {
            parseTypesSection(prog);
        } else if (line.find(".CODE") == 0) {
            parseCodeSection(prog);
        } else {
            pos++;
        }
    }

    return prog;
}

void VM::buildLabelMap() {
    labelMap.clear();
    for (int i = 0; i < (int)currentCode->size(); i++) {
        if ((*currentCode)[i].op == OpCode::LABEL) {
            labelMap[(*currentCode)[i].dest] = i;
        }
    }
}

double VM::getNumberValue(const std::string& name) {
    if (name.empty()) return 0;

    if (isdigit(name[0]) || name[0] == '-') {
        return std::stod(name);
    }

    if (!callStack.empty()) {
        auto& locals = callStack.back().locals;
        auto it = locals.find(name);
        if (it != locals.end()) return it->second;

        auto& params = callStack.back().params;
        auto& func = program.functions[callStack.back().functionName];
        for (size_t i = 0; i < func.params.size(); i++) {
            if (func.params[i] == name && i < params.size()) {
                return params[i];
            }
        }
    }

    if (name == "PI") return 3.14159265358979323846;
    if (name == "E")  return 2.71828182845904523536;

    return 0;
}

std::string VM::getStringValue(const std::string& name) {
    if (!callStack.empty()) {
        auto& stringVars = callStack.back().stringVars;
        auto it = stringVars.find(name);
        if (it != stringVars.end()) return it->second;
    }
    return "";
}

bool VM::isStringVar(const std::string& name) {
    if (!callStack.empty()) {
        return callStack.back().stringVars.find(name) != callStack.back().stringVars.end();
    }
    return false;
}

void VM::setNumberValue(const std::string& name, double value) {
    if (!callStack.empty()) {
        callStack.back().locals[name] = value;
        callStack.back().stringVars.erase(name);
        callStack.back().boolVars.erase(name);
    }
}

void VM::setStringValue(const std::string& name, const std::string& value) {
    if (!callStack.empty()) {
        callStack.back().stringVars[name] = value;
        callStack.back().locals[name] = 0;
    }
}

bool VM::isHandleVar(const std::string& name) {
    if (callStack.empty()) return false;
    return callStack.back().handleTypes.find(name) != callStack.back().handleTypes.end();
}

std::string VM::getHandleType(const std::string& name) {
    if (callStack.empty()) return "";
    auto it = callStack.back().handleTypes.find(name);
    if (it != callStack.back().handleTypes.end()) return it->second;
    return "";
}

void VM::setHandleType(const std::string& name, const std::string& typeName) {
    if (callStack.empty()) return;
    if (typeName.empty()) {
        callStack.back().handleTypes.erase(name);
    } else {
        callStack.back().handleTypes[name] = typeName;
    }
}

bool VM::isBooleanVar(const std::string& name) {
    if (callStack.empty()) return false;
    return callStack.back().boolVars.find(name) != callStack.back().boolVars.end();
}

void VM::setBooleanVar(const std::string& name) {
    if (callStack.empty()) return;
    callStack.back().boolVars[name] = true;
}

void VM::execute(const Instruction& instr) {
    switch (instr.op) {
        case OpCode::ASSIGN: {
            if (instr.arg1.empty()) break;
            if (instr.arg1 == "true" || instr.arg1 == "false") {
                setNumberValue(instr.dest, instr.arg1 == "true" ? 1.0 : 0.0);
                setBooleanVar(instr.dest);
            } else if (isdigit(instr.arg1[0]) || instr.arg1[0] == '-' || instr.arg1[0] == '"') {
                if (instr.arg1.find('"') == 0) {
                    std::string s = instr.arg1.substr(1, instr.arg1.size() - 2);
                    setStringValue(instr.dest, s);
                } else {
                    setNumberValue(instr.dest, std::stod(instr.arg1));
                }
            } else if (isStringVar(instr.arg1)) {
                setStringValue(instr.dest, getStringValue(instr.arg1));
            } else {
                double val = getNumberValue(instr.arg1);
                setNumberValue(instr.dest, val);
                if (isHandleVar(instr.arg1)) {
                    setHandleType(instr.dest, getHandleType(instr.arg1));
                }
                if (isBooleanVar(instr.arg1)) {
                    setBooleanVar(instr.dest);
                }
            }
            break;
        }

        case OpCode::LOAD_STRING: {
            int idx = 0;
            std::string label = instr.arg1;
            if (label.find('s') == 0) {
                idx = std::stoi(label.substr(1));
            }
            if (idx >= 0 && idx < (int)program.stringPool.size()) {
                setStringValue(instr.dest, program.stringPool[idx]);
            }
            break;
        }

        case OpCode::ADD: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a + b);
            break;
        }

        case OpCode::SUB: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a - b);
            break;
        }

        case OpCode::MUL: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a * b);
            break;
        }

        case OpCode::DIV: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            if (b == 0) {
                std::cerr << "Error en tiempo de ejecucion: division por cero" << std::endl;
                pc = (int)currentCode->size();
                return;
            }
            setNumberValue(instr.dest, a / b);
            break;
        }

        case OpCode::POW: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, std::pow(a, b));
            break;
        }

        case OpCode::MOD: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            if (b == 0) {
                std::cerr << "Error en tiempo de ejecucion: modulo por cero" << std::endl;
                pc = (int)currentCode->size();
                return;
            }
            setNumberValue(instr.dest, std::fmod(a, b));
            break;
        }

        case OpCode::LT: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a < b ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::GT: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a > b ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::LE: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a <= b ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::GE: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, a >= b ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::EQ: {
            if (isStringVar(instr.arg1) && isStringVar(instr.arg2)) {
                setNumberValue(instr.dest, getStringValue(instr.arg1) == getStringValue(instr.arg2) ? 1 : 0);
            } else {
                double a = getNumberValue(instr.arg1);
                double b = getNumberValue(instr.arg2);
                setNumberValue(instr.dest, a == b ? 1 : 0);
            }
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::NE: {
            if (isStringVar(instr.arg1) && isStringVar(instr.arg2)) {
                setNumberValue(instr.dest, getStringValue(instr.arg1) != getStringValue(instr.arg2) ? 1 : 0);
            } else {
                double a = getNumberValue(instr.arg1);
                double b = getNumberValue(instr.arg2);
                setNumberValue(instr.dest, a != b ? 1 : 0);
            }
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::NOT_OP: {
            double a = getNumberValue(instr.arg1);
            setNumberValue(instr.dest, a == 0 ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::AND_OP: {
            if (isStringVar(instr.arg1)) {
                std::string result = getStringValue(instr.arg1);
                if (isStringVar(instr.arg2)) {
                    result += getStringValue(instr.arg2);
                } else if (isBooleanVar(instr.arg2)) {
                    double b = getNumberValue(instr.arg2);
                    result += (b != 0) ? "True" : "False";
                } else {
                    double b = getNumberValue(instr.arg2);
                    if (b == (int)b) {
                        result += std::to_string((int)b);
                    } else {
                        result += std::to_string(b);
                    }
                }
                setStringValue(instr.dest, result);
            } else if (isStringVar(instr.arg2)) {
                std::string leftStr;
                if (isBooleanVar(instr.arg1)) {
                    double a = getNumberValue(instr.arg1);
                    leftStr = (a != 0) ? "True" : "False";
                } else {
                    double a = getNumberValue(instr.arg1);
                    if (a == (int)a) {
                        leftStr = std::to_string((int)a);
                    } else {
                        leftStr = std::to_string(a);
                    }
                }
                leftStr += getStringValue(instr.arg2);
                setStringValue(instr.dest, leftStr);
            } else {
                double a = getNumberValue(instr.arg1);
                double b = getNumberValue(instr.arg2);
                setNumberValue(instr.dest, (a != 0 && b != 0) ? 1 : 0);
                setBooleanVar(instr.dest);
            }
            break;
        }

        case OpCode::OR_OP: {
            double a = getNumberValue(instr.arg1);
            double b = getNumberValue(instr.arg2);
            setNumberValue(instr.dest, (a != 0 || b != 0) ? 1 : 0);
            setBooleanVar(instr.dest);
            break;
        }

        case OpCode::PRINT: {
            if (isStringVar(instr.arg1)) {
                outputBuffer.push_back(getStringValue(instr.arg1));
                std::cout << getStringValue(instr.arg1) << std::endl;
            } else if (isBooleanVar(instr.arg1)) {
                double val = getNumberValue(instr.arg1);
                std::string s = (val != 0) ? "True" : "False";
                outputBuffer.push_back(s);
                std::cout << s << std::endl;
            } else {
                double val = getNumberValue(instr.arg1);
                if (val == (int)val) {
                    outputBuffer.push_back(std::to_string((int)val));
                    std::cout << (int)val << std::endl;
                } else {
                    outputBuffer.push_back(std::to_string(val));
                    std::cout << val << std::endl;
                }
            }
            break;
        }

        case OpCode::LABEL: {
            break;
        }

        case OpCode::GOTO: {
            auto it = labelMap.find(instr.dest);
            if (it != labelMap.end()) {
                pc = it->second;
            }
            break;
        }

        case OpCode::IF_GOTO: {
            double cond = getNumberValue(instr.arg1);
            if (cond != 0) {
                auto it = labelMap.find(instr.dest);
                if (it != labelMap.end()) {
                    pc = it->second;
                }
            }
            break;
        }

        case OpCode::PARAM: {
            if (!callStack.empty()) {
                double val = getNumberValue(instr.arg1);
                callStack.back().params.push_back(val);
                if (isStringVar(instr.arg1)) {
                    callStack.back().paramStringValues.push_back(getStringValue(instr.arg1));
                } else {
                    callStack.back().paramStringValues.push_back("");
                }
                if (isHandleVar(instr.arg1)) {
                    callStack.back().paramHandleTypes.push_back(getHandleType(instr.arg1));
                } else {
                    callStack.back().paramHandleTypes.push_back("");
                }
                callStack.back().paramBoolFlags.push_back(isBooleanVar(instr.arg1));
            }
            break;
        }

        case OpCode::CALL: {
            std::vector<double> args;
            std::vector<std::string> argHandleTypes;
            std::vector<std::string> argStringValues;
            std::vector<bool> argBoolFlags;
            if (!callStack.empty()) {
                args = callStack.back().params;
                argHandleTypes = callStack.back().paramHandleTypes;
                argStringValues = callStack.back().paramStringValues;
                argBoolFlags = callStack.back().paramBoolFlags;
                callStack.back().params.clear();
                callStack.back().paramHandleTypes.clear();
                callStack.back().paramStringValues.clear();
                callStack.back().paramBoolFlags.clear();
                callStack.back().returnValueVar = instr.dest;
                callStack.back().returnPC = pc;
            }
            callFunction(instr.arg1, args, argHandleTypes, argStringValues, argBoolFlags);
            break;
        }

        case OpCode::RETURN: {
            double val = getNumberValue(instr.arg1);
            bool retIsString = isStringVar(instr.arg1);
            bool retIsBoolean = isBooleanVar(instr.arg1);
            bool retIsHandle = isHandleVar(instr.arg1);
            std::string retStringVal = retIsString ? getStringValue(instr.arg1) : "";
            std::string retHandleType = retIsHandle ? getHandleType(instr.arg1) : "";
            std::string retDestVar;
            
            if (callStack.size() > 1) {
                retDestVar = callStack[callStack.size() - 2].returnValueVar;
            }
            
            returnFromFunction(val);
            
            if (!callStack.empty() && !retDestVar.empty()) {
                if (retIsString) {
                    setStringValue(retDestVar, retStringVal);
                } else {
                    setNumberValue(retDestVar, val);
                    if (retIsBoolean) {
                        setBooleanVar(retDestVar);
                    }
                    if (retIsHandle) {
                        setHandleType(retDestVar, retHandleType);
                    }
                }
            }
            break;
        }

        case OpCode::HALT: {
            pc = (int)currentCode->size();
            break;
        }

        case OpCode::ALLOCATE: {
            std::string typeName = instr.arg1;
            auto* td = program.types.find(typeName) != program.types.end() ? &program.types[typeName] : nullptr;
            if (td) {
                HeapObject obj;
                obj.typeName = typeName;
                obj.attrs.resize(td->attrs.size(), 0);
                obj.strAttrs.resize(td->attrs.size(), "");
                obj.handleAttrTypes.resize(td->attrs.size(), "");
                obj.boolAttrs.resize(td->attrs.size(), false);
                heap.push_back(obj);
                double handle = (double)(heap.size() - 1);
                setNumberValue(instr.dest, handle);
                setHandleType(instr.dest, typeName);
            } else {
                setNumberValue(instr.dest, 0);
            }
            break;
        }

        case OpCode::GETATTR: {
            std::string objVar = instr.arg1;
            std::string attrName = instr.arg2;
            double handle = getNumberValue(objVar);
            int idx = (int)handle;
            if (idx >= 0 && idx < (int)heap.size()) {
                HeapObject& obj = heap[idx];
                auto* td = program.types.find(obj.typeName) != program.types.end()
                    ? &program.types[obj.typeName] : nullptr;
                if (td) {
                    for (size_t i = 0; i < td->attrs.size(); i++) {
                        if (td->attrs[i] == attrName) {
                            if (!obj.strAttrs[i].empty()) {
                                setStringValue(instr.dest, obj.strAttrs[i]);
                            } else if (!obj.handleAttrTypes[i].empty()) {
                                setNumberValue(instr.dest, obj.attrs[i]);
                                setHandleType(instr.dest, obj.handleAttrTypes[i]);
                            } else {
                                setNumberValue(instr.dest, obj.attrs[i]);
                                if (obj.boolAttrs[i]) {
                                    setBooleanVar(instr.dest);
                                }
                            }
                            break;
                        }
                    }
                }
            }
            break;
        }

        case OpCode::SETATTR: {
            std::string objVar = instr.arg1;
            std::string attrName = instr.arg2;
            std::string valVar = instr.dest;
            double handle = getNumberValue(objVar);
            int idx = (int)handle;
            if (idx >= 0 && idx < (int)heap.size()) {
                HeapObject& obj = heap[idx];
                auto* td = program.types.find(obj.typeName) != program.types.end()
                    ? &program.types[obj.typeName] : nullptr;
                if (td) {
                    for (size_t i = 0; i < td->attrs.size(); i++) {
                        if (td->attrs[i] == attrName) {
                            if (isStringVar(valVar)) {
                                obj.strAttrs[i] = getStringValue(valVar);
                                obj.attrs[i] = 0;
                                obj.handleAttrTypes[i] = "";
                                obj.boolAttrs[i] = false;
                            } else if (isHandleVar(valVar)) {
                                obj.attrs[i] = getNumberValue(valVar);
                                obj.strAttrs[i] = "";
                                obj.handleAttrTypes[i] = getHandleType(valVar);
                                obj.boolAttrs[i] = false;
                            } else {
                                obj.attrs[i] = getNumberValue(valVar);
                                obj.strAttrs[i] = "";
                                obj.handleAttrTypes[i] = "";
                                obj.boolAttrs[i] = isBooleanVar(valVar);
                            }
                            break;
                        }
                    }
                }
            }
            break;
        }

        case OpCode::VCALL: {
            std::string objVar = instr.arg1;
            std::string methodName = instr.arg2;
            double handle = getNumberValue(objVar);
            int idx = (int)handle;

            // Read and consume params (method arguments)
            std::vector<double> args;
            std::vector<std::string> argHandleTypes;
            std::vector<std::string> argStringValues;
            std::vector<bool> argBoolFlags;
            if (!callStack.empty()) {
                args = callStack.back().params;
                argHandleTypes = callStack.back().paramHandleTypes;
                argStringValues = callStack.back().paramStringValues;
                argBoolFlags = callStack.back().paramBoolFlags;
                callStack.back().params.clear();
                callStack.back().paramHandleTypes.clear();
                callStack.back().paramStringValues.clear();
                callStack.back().paramBoolFlags.clear();
            }

            std::string typeName;
            if (isHandleVar(objVar)) {
                typeName = getHandleType(objVar);
            } else if (idx >= 0 && idx < (int)heap.size()) {
                typeName = heap[idx].typeName;
            }

            if (!typeName.empty()) {
                if (typeName == "Vector") {
                    int vecIdx = (int)getNumberValue(objVar);
                    if (vecIdx >= 0 && vecIdx < (int)vectors.size()) {
                        if (methodName == "size") {
                            double sizeResult = (double)vectors[vecIdx].elements.size();
                            setNumberValue(instr.dest, sizeResult);
                        } else if (methodName == "append" && !args.empty()) {
                            auto& vec = vectors[vecIdx];
                            double val = args[0];
                            bool isStr = !argStringValues.empty() && !argStringValues[0].empty();
                            bool isHandle = !argHandleTypes.empty() && !argHandleTypes[0].empty();
                            bool isBool = !argBoolFlags.empty() && argBoolFlags[0];
                            if (isStr) {
                                vec.elementType = "String";
                                vec.stringElements.push_back(argStringValues[0]);
                                vec.elements.push_back(0);
                                vec.handleTypes.push_back("");
                                vec.boolElements.push_back(false);
                            } else if (isHandle) {
                                vec.elementType = argHandleTypes[0];
                                vec.elements.push_back(val);
                                vec.stringElements.push_back("");
                                vec.handleTypes.push_back(argHandleTypes[0]);
                                vec.boolElements.push_back(false);
                            } else {
                                vec.elements.push_back(val);
                                vec.stringElements.push_back("");
                                vec.handleTypes.push_back("");
                                vec.boolElements.push_back(isBool);
                            }
                            setNumberValue(instr.dest, 0);
                        }
                        break;
                    }
                    // Fall through to normal dispatch for user-defined types named "Vector"
                }

                auto* td = program.types.find(typeName) != program.types.end()
                    ? &program.types[typeName] : nullptr;
                if (td) {
                    std::string funcName;
                    for (auto& entry : td->vtable) {
                        if (entry.first == methodName) {
                            funcName = entry.second;
                            break;
                        }
                    }
                    if (!funcName.empty()) {
                        std::vector<double> newArgs;
                        newArgs.push_back(handle);
                        newArgs.insert(newArgs.end(), args.begin(), args.end());

                        std::vector<std::string> newArgHandleTypes;
                        newArgHandleTypes.push_back(typeName);
                        newArgHandleTypes.insert(newArgHandleTypes.end(), argHandleTypes.begin(), argHandleTypes.end());

                        std::vector<std::string> newArgStringValues;
                        newArgStringValues.push_back("");
                        newArgStringValues.insert(newArgStringValues.end(), argStringValues.begin(), argStringValues.end());

                        if (!callStack.empty()) {
                            callStack.back().returnValueVar = instr.dest;
                            callStack.back().returnPC = pc;
                        }
                        callFunction(funcName, newArgs, newArgHandleTypes, newArgStringValues);
                    }
                }
            }
            break;
        }

        case OpCode::VNEW: {
            VectorObject vec;
            vectors.push_back(vec);
            double handle = (double)(vectors.size() - 1);
            setNumberValue(instr.dest, handle);
            setHandleType(instr.dest, "Vector");
            break;
        }

        case OpCode::IS_OP: {
            std::string objVar = instr.arg1;
            std::string typeName = instr.arg2;

            double handle = getNumberValue(objVar);
            int idx = (int)handle;

            bool result = false;
            if (typeName == "Number") {
                if (!isStringVar(objVar) && !isHandleVar(objVar)) {
                    result = true;
                }
            } else if (typeName == "String") {
                if (isStringVar(objVar)) {
                    result = true;
                }
            } else if (typeName == "Boolean") {
                double val = getNumberValue(objVar);
                if (!isStringVar(objVar) && !isHandleVar(objVar) && (val == 0 || val == 1)) {
                    result = true;
                }
            } else if (typeName == "Object") {
                result = true;
            } else if (isHandleVar(objVar)) {
                std::string objType = getHandleType(objVar);
                if (objType == typeName) {
                    result = true;
                } else {
                    auto* td = program.types.find(objType) != program.types.end()
                        ? &program.types[objType] : nullptr;
                    while (td) {
                        if (td->parentName == typeName) {
                            result = true;
                            break;
                        }
                        td = program.types.find(td->parentName) != program.types.end()
                            ? &program.types[td->parentName] : nullptr;
                    }
                }
            } else if (idx >= 0 && idx < (int)heap.size()) {
                std::string objType = heap[idx].typeName;
                if (objType == typeName) {
                    result = true;
                } else {
                    auto* td = program.types.find(objType) != program.types.end()
                        ? &program.types[objType] : nullptr;
                    while (td) {
                        if (td->parentName == typeName) {
                            result = true;
                            break;
                        }
                        td = program.types.find(td->parentName) != program.types.end()
                            ? &program.types[td->parentName] : nullptr;
                    }
                }
            }
            setNumberValue(instr.dest, result ? 1 : 0);
            break;
        }

        case OpCode::AS_OP: {
            std::string objVar = instr.arg1;
            std::string typeName = instr.arg2;

            double handle = getNumberValue(objVar);
            int idx = (int)handle;

            bool passed = false;
            std::string actualType;

            if (typeName == "Number") {
                if (!isStringVar(objVar) && !isHandleVar(objVar)) passed = true;
            } else if (typeName == "String") {
                if (isStringVar(objVar)) passed = true;
            } else if (typeName == "Boolean") {
                double val = getNumberValue(objVar);
                if (!isStringVar(objVar) && !isHandleVar(objVar) && (val == 0 || val == 1)) passed = true;
            } else if (typeName == "Object") {
                passed = true;
            } else if (isHandleVar(objVar)) {
                actualType = getHandleType(objVar);
                if (actualType == typeName) passed = true;
                else {
                    auto* td = program.types.find(actualType) != program.types.end() ? &program.types[actualType] : nullptr;
                    while (td) {
                        if (td->parentName == typeName) { passed = true; break; }
                        td = program.types.find(td->parentName) != program.types.end() ? &program.types[td->parentName] : nullptr;
                    }
                }
            } else if (idx >= 0 && idx < (int)heap.size()) {
                actualType = heap[idx].typeName;
                if (actualType == typeName) passed = true;
                else {
                    auto* td = program.types.find(actualType) != program.types.end() ? &program.types[actualType] : nullptr;
                    while (td) {
                        if (td->parentName == typeName) { passed = true; break; }
                        td = program.types.find(td->parentName) != program.types.end() ? &program.types[td->parentName] : nullptr;
                    }
                }
            }

            if (passed) {
                setNumberValue(instr.dest, handle);
                setHandleType(instr.dest, actualType.empty() ? typeName : actualType);
            } else {
                setNumberValue(instr.dest, 0);
                setHandleType(instr.dest, "");
            }
            break;
        }

        default:
            break;
    }
}

void VM::callFunction(const std::string& name, const std::vector<double>& args, const std::vector<std::string>& argHandleTypes, const std::vector<std::string>& argStringValues, const std::vector<bool>& argBoolFlags) {
    double result = 0;

    if (name == "sin" && args.size() == 1) {
        result = std::sin(args[0]);
    } else if (name == "cos" && args.size() == 1) {
        result = std::cos(args[0]);
    } else if (name == "tan" && args.size() == 1) {
        result = std::tan(args[0]);
    } else if (name == "sqrt" && args.size() == 1) {
        result = std::sqrt(args[0]);
    } else if (name == "exp" && args.size() == 1) {
        result = std::exp(args[0]);
    } else if (name == "log" && args.size() == 2) {
        result = std::log(args[1]) / std::log(args[0]);
    } else if (name == "rand") {
        result = (double)std::rand() / RAND_MAX;
    } else if (name == "range" && args.size() == 2) {
        RangeState rs;
        rs.start = args[0];
        rs.end = args[1];
        rs.current = rs.start - 1;
        rangeObjects.push_back(rs);
        result = (double)(rangeObjects.size() - 1);
    } else if (name == "__method_next" && args.size() == 1) {
        int handle = (int)args[0];
        if (handle >= 0 && handle < (int)rangeObjects.size()) {
            rangeObjects[handle].current++;
            result = (rangeObjects[handle].current < rangeObjects[handle].end) ? 1.0 : 0.0;
        }
    } else if (name == "__method_current" && args.size() == 1) {
        int handle = (int)args[0];
        if (handle >= 0 && handle < (int)rangeObjects.size()) {
            result = rangeObjects[handle].current;
        }
    } else if (name == "vector_get" && args.size() == 2) {
        int handle = (int)args[0];
        int idx = (int)args[1];
        if (handle >= 0 && handle < (int)vectors.size() && idx >= 0 && idx < (int)vectors[handle].elements.size()) {
            auto& vec = vectors[handle];
            if (!vec.stringElements[idx].empty()) {
                if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                    setStringValue(callStack.back().returnValueVar, vec.stringElements[idx]);
                    callStack.back().returnValueVar = "";
                }
                return;
            } else if (!vec.handleTypes[idx].empty()) {
                result = vec.elements[idx];
                if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                    setNumberValue(callStack.back().returnValueVar, result);
                    setHandleType(callStack.back().returnValueVar, vec.handleTypes[idx]);
                    callStack.back().returnValueVar = "";
                }
                return;
            } else if (vec.elementType == "String") {
                if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                    setStringValue(callStack.back().returnValueVar, "");
                    callStack.back().returnValueVar = "";
                }
                return;
            } else if (!vec.elementType.empty() && vec.elementType != "Number") {
                result = vec.elements[idx];
                if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                    setNumberValue(callStack.back().returnValueVar, result);
                    setHandleType(callStack.back().returnValueVar, vec.elementType);
                    callStack.back().returnValueVar = "";
                }
                return;
            } else {
                result = vec.elements[idx];
                if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                    if (idx < (int)vec.boolElements.size() && vec.boolElements[idx]) {
                        setNumberValue(callStack.back().returnValueVar, result);
                        setBooleanVar(callStack.back().returnValueVar);
                        callStack.back().returnValueVar = "";
                        return;
                    }
                }
            }
        }
    } else if (name == "vector_set" && args.size() == 3) {
        int handle = (int)args[0];
        int idx = (int)args[1];
        if (handle >= 0 && handle < (int)vectors.size() && idx >= 0) {
            auto& vec = vectors[handle];
            if (idx >= (int)vec.elements.size()) {
                vec.elements.resize(idx + 1, 0);
                vec.stringElements.resize(idx + 1, "");
                vec.handleTypes.resize(idx + 1, "");
                vec.boolElements.resize(idx + 1, false);
            }
            bool isStr = argStringValues.size() > 2 && !argStringValues[2].empty();
            bool isHandle = argHandleTypes.size() > 2 && !argHandleTypes[2].empty();
            bool isBool = argBoolFlags.size() > 2 && argBoolFlags[2];
            if (isStr) {
                vec.elementType = "String";
                vec.stringElements[idx] = argStringValues[2];
                vec.elements[idx] = 0;
                vec.handleTypes[idx] = "";
                vec.boolElements[idx] = false;
            } else if (isHandle) {
                vec.elementType = argHandleTypes[2];
                vec.elements[idx] = args[2];
                vec.stringElements[idx] = "";
                vec.handleTypes[idx] = argHandleTypes[2];
                vec.boolElements[idx] = false;
            } else {
                vec.elements[idx] = args[2];
                vec.stringElements[idx] = "";
                vec.handleTypes[idx] = "";
                vec.boolElements[idx] = isBool;
            }
            result = (double)handle;
        }
    } else if (name == "vector_next" && args.size() == 1) {
        int handle = (int)args[0];
        if (handle >= 0 && handle < (int)vectors.size()) {
            auto& vec = vectors[handle];
            vec.currentIndex++;
            result = (vec.currentIndex < (int)vec.elements.size()) ? 1.0 : 0.0;
        }
    } else if (name == "vector_current" && args.size() == 1) {
        int handle = (int)args[0];
        if (handle >= 0 && handle < (int)vectors.size()) {
            auto& vec = vectors[handle];
            int idx = vec.currentIndex;
            if (idx >= 0 && idx < (int)vec.elements.size()) {
                if (!vec.stringElements[idx].empty()) {
                    if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                        setStringValue(callStack.back().returnValueVar, vec.stringElements[idx]);
                        callStack.back().returnValueVar = "";
                    }
                    return;
                } else if (!vec.handleTypes[idx].empty()) {
                    result = vec.elements[idx];
                    if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                        setNumberValue(callStack.back().returnValueVar, result);
                        setHandleType(callStack.back().returnValueVar, vec.handleTypes[idx]);
                        callStack.back().returnValueVar = "";
                    }
                    return;
                } else if (vec.elementType == "String") {
                    if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                        setStringValue(callStack.back().returnValueVar, "");
                        callStack.back().returnValueVar = "";
                    }
                    return;
                } else if (!vec.elementType.empty() && vec.elementType != "Number") {
                    result = vec.elements[idx];
                    if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
                        setNumberValue(callStack.back().returnValueVar, result);
                        setHandleType(callStack.back().returnValueVar, vec.elementType);
                        callStack.back().returnValueVar = "";
                    }
                    return;
                } else {
                    result = vec.elements[idx];
                }
            }
        }
    } else {
        auto it = program.functions.find(name);
        if (it == program.functions.end()) return;

        Frame frame;
        frame.functionName = name;
        frame.params = args;
        frame.paramHandleTypes = argHandleTypes;
        frame.returnPC = pc;

        for (size_t i = 0; i < it->second.params.size() && i < args.size(); i++) {
            if (i < argStringValues.size() && !argStringValues[i].empty()) {
                frame.stringVars[it->second.params[i]] = argStringValues[i];
                frame.locals[it->second.params[i]] = 0;
            } else {
                frame.locals[it->second.params[i]] = args[i];
            }
            if (i < argHandleTypes.size() && !argHandleTypes[i].empty()) {
                frame.handleTypes[it->second.params[i]] = argHandleTypes[i];
            }
        }
        frame.params.clear();
        frame.paramHandleTypes.clear();

        currentCode = &it->second.code;
        buildLabelMap();
        pc = 0;

        callStack.push_back(frame);
        return;
    }

    if (!callStack.empty() && !callStack.back().returnValueVar.empty()) {
        setNumberValue(callStack.back().returnValueVar, result);
        callStack.back().returnValueVar = "";
    }
}

void VM::returnFromFunction(double value) {
    callStack.pop_back();

    if (callStack.empty()) {
        pc = (int)currentCode->size();
        return;
    }

    std::string prevFunc = callStack.back().functionName;
    auto it = program.functions.find(prevFunc);
    if (it != program.functions.end()) {
        currentCode = &it->second.code;
    }
    buildLabelMap();
    pc = callStack.back().returnPC;
}

void VM::load(const BannerProgram& prog) {
    program = prog;
    outputBuffer.clear();
    callStack.clear();
    rangeObjects.clear();
    vectors.clear();
    heap.clear();
    // Dummy at index 0 so real object handles start at 1 (0 = null)
    HeapObject dummy;
    dummy.typeName = "";
    heap.push_back(dummy);
    VectorObject dummyVec;
    vectors.push_back(dummyVec);
    pc = 0;
}

void VM::run() {
    static bool seeded = false;
    if (!seeded) { std::srand(std::random_device{}()); seeded = true; }

    auto it = program.functions.find("entry");
    if (it == program.functions.end()) return;

    Frame frame;
    frame.functionName = "entry";
    callStack.push_back(frame);

    currentCode = &program.functions["entry"].code;
    buildLabelMap();
    pc = 0;

    int maxSteps = 10000;
    int steps = 0;
    while (pc >= 0 && pc < (int)currentCode->size() && steps < maxSteps) {
        Instruction instr = (*currentCode)[pc];
        pc++;
        execute(instr);
        steps++;
    }
    if (steps >= maxSteps && callStack.size() > 1) {
        std::cerr << "VM DEBUG: function=" << callStack.back().functionName << " pc=" << (pc-1) << " frames=" << callStack.size() << " codeSize=" << currentCode->size() << std::endl;
    }

    callStack.clear();
    currentCode = nullptr;
}
