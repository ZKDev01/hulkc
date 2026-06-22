#include "codegen/CCodeGenerator.hpp"
#include <algorithm>
#include <fstream>
#include <cstdlib>
#include <set>
#include <map>

//=============================================================================
// RUNTIME (embedded in generated output.c)
//=============================================================================
static const char* RUNTIME = R"(
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define HULK_NUM 0
#define HULK_STR 1
#define HULK_BOOL 2
#define HULK_OBJ 3
#define HULK_NUL 4
#define HULK_VEC 5

typedef struct { int type; double num; char* str; int boolean; void* obj; } HulkValue;
typedef struct { int typeTag; void** vtable; int attrCount; } HulkObject;
typedef struct { HulkValue* data; int size; int capacity; } HulkVectorData;

static HulkValue hulk_num(double v) { HulkValue r; r.type=HULK_NUM; r.num=v; r.str=0; r.boolean=0; r.obj=0; return r; }
static HulkValue hulk_str(const char* v) { HulkValue r; r.type=HULK_STR; r.num=0; r.str=strdup(v?v:""); r.boolean=0; r.obj=0; return r; }
static HulkValue hulk_bool(int v) { HulkValue r; r.type=HULK_BOOL; r.num=0; r.str=0; r.boolean=v; r.obj=0; return r; }
static HulkValue hulk_nul() { HulkValue r; r.type=HULK_NUL; r.num=0; r.str=0; r.boolean=0; r.obj=0; return r; }
static HulkValue hulk_obj(void* v) { HulkValue r; r.type=v?HULK_OBJ:HULK_NUL; r.num=0; r.str=0; r.boolean=0; r.obj=v; return r; }

static int hulk_truthy(HulkValue v) {
    if(v.type==HULK_BOOL) return v.boolean;
    if(v.type==HULK_NUM) return v.num!=0;
    if(v.type==HULK_STR) return v.str&&v.str[0];
    if(v.type==HULK_OBJ) return v.obj!=0;
    return 0;
}

static void hulk_print_val(HulkValue v) {
    if(v.type==HULK_NUM) { if(v.num==floor(v.num)) printf("%.0f",v.num); else printf("%g",v.num); }
    else if(v.type==HULK_STR) printf("%s",v.str?v.str:"");
    else if(v.type==HULK_BOOL) printf(v.boolean?"true":"false");
    else if(v.type==HULK_NUL) printf("null");
    else if(v.type==HULK_OBJ) printf("<object>");
    else if(v.type==HULK_VEC) printf("<vector>");
}

static HulkValue hulk_add(HulkValue a, HulkValue b) {
    if(a.type==HULK_NUM&&b.type==HULK_NUM) return hulk_num(a.num+b.num);
    if(a.type==HULK_STR||b.type==HULK_STR){
        char buf[4096]; buf[0]=0;
        if(a.type==HULK_STR) strcat(buf,a.str?a.str:"");
        else{char tmp[64];sprintf(tmp,"%g",a.num);strcat(buf,tmp);}
        if(b.type==HULK_STR) strcat(buf,b.str?b.str:"");
        else{char tmp[64];sprintf(tmp,"%g",b.num);strcat(buf,tmp);}
        return hulk_str(buf);
    }
    return hulk_num(0);
}
static HulkValue hulk_sub(HulkValue a,HulkValue b){return hulk_num(a.num-b.num);}
static HulkValue hulk_mul(HulkValue a,HulkValue b){return hulk_num(a.num*b.num);}
static HulkValue hulk_div(HulkValue a,HulkValue b){return hulk_num(a.num/b.num);}
static HulkValue hulk_pow(HulkValue a,HulkValue b){return hulk_num(pow(a.num,b.num));}
static HulkValue hulk_mod(HulkValue a,HulkValue b){return hulk_num(fmod(a.num,b.num));}
static HulkValue hulk_neg(HulkValue a){return hulk_num(-a.num);}
static HulkValue hulk_not(HulkValue a){return hulk_bool(!hulk_truthy(a));}
static HulkValue hulk_eq(HulkValue a,HulkValue b){
    if(a.type!=b.type)return hulk_bool(0);
    if(a.type==HULK_NUM)return hulk_bool(a.num==b.num);
    if(a.type==HULK_STR)return hulk_bool(strcmp(a.str?a.str:"",b.str?b.str:"")==0);
    if(a.type==HULK_BOOL)return hulk_bool(a.boolean==b.boolean);
    return hulk_bool(0);
}
static HulkValue hulk_neq(HulkValue a,HulkValue b){HulkValue r=hulk_eq(a,b);r.boolean=!r.boolean;return r;}
static HulkValue hulk_lt(HulkValue a,HulkValue b){return hulk_bool(a.num<b.num);}
static HulkValue hulk_gt(HulkValue a,HulkValue b){return hulk_bool(a.num>b.num);}
static HulkValue hulk_le(HulkValue a,HulkValue b){return hulk_bool(a.num<=b.num);}
static HulkValue hulk_ge(HulkValue a,HulkValue b){return hulk_bool(a.num>=b.num);}
static HulkValue hulk_and(HulkValue a,HulkValue b){return hulk_bool(hulk_truthy(a)&&hulk_truthy(b));}
static HulkValue hulk_or(HulkValue a,HulkValue b){return hulk_bool(hulk_truthy(a)||hulk_truthy(b));}

static HulkVectorData* hulk_vec_new(){
    HulkVectorData*v=(HulkVectorData*)malloc(sizeof(HulkVectorData));
    v->data=0;v->size=0;v->capacity=0;return v;
}
static void hulk_vec_push(HulkVectorData*v,HulkValue val){
    if(v->size>=v->capacity){v->capacity=v->capacity?v->capacity*2:4;v->data=(HulkValue*)realloc(v->data,v->capacity*sizeof(HulkValue));}
    v->data[v->size++]=val;
}
static HulkValue hulk_vec_get(HulkVectorData*v,int idx){
    if(idx<0||idx>=v->size){fprintf(stderr,"Runtime: index out of bounds\n");exit(1);}
    return v->data[idx];
}
static void hulk_vec_set(HulkVectorData*v,int idx,HulkValue val){
    if(idx<0||idx>=v->size){fprintf(stderr,"Runtime: index out of bounds\n");exit(1);}
    v->data[idx]=val;
}
static int hulk_vec_len(HulkVectorData*v){return v->size;}

typedef struct{double s;double e;double c;}HulkRange;
static HulkRange* hulk_range(double s,double e){
    HulkRange*r=(HulkRange*)malloc(sizeof(HulkRange));r->s=s;r->e=e;r->c=s;return r;
}
static int hulk_range_has(HulkRange*r){return r->c<r->e;}
static double hulk_range_val(HulkRange*r){return r->c;}

static void* hulk_alloc(int tag,void**vtable,int attrCount){
    size_t sz=sizeof(HulkObject)+attrCount*sizeof(HulkValue);
    HulkObject*o=(HulkObject*)malloc(sz);
    memset(o,0,sz);o->typeTag=tag;o->vtable=vtable;o->attrCount=attrCount;
    return o;
}
static HulkValue hulk_getattr(HulkValue obj,int idx){
    if(obj.type!=HULK_OBJ||!obj.obj)return hulk_nul();
    return ((HulkValue*)((char*)obj.obj+sizeof(HulkObject)))[idx];
}
static void hulk_setattr(HulkValue obj,int idx,HulkValue val){
    if(obj.type!=HULK_OBJ||!obj.obj)return;
    ((HulkValue*)((char*)obj.obj+sizeof(HulkObject)))[idx]=val;
}

static int _typeParents[256];
void _hulk_initType(int tag,int parent){if(tag<256)_typeParents[tag]=parent;}
static int hulk_is_type(HulkValue v,int tag){
    if(v.type!=HULK_OBJ||!v.obj)return 0;
    int t=((HulkObject*)v.obj)->typeTag;
    while(t>=0){if(t==tag)return 1;if(t>=256)return 0;t=_typeParents[t];}
    return 0;
}

// Built-in functions for codegen
static HulkValue func_sin(HulkValue x){return hulk_num(sin(x.num));}
static HulkValue func_cos(HulkValue x){return hulk_num(cos(x.num));}
static HulkValue func_tan(HulkValue x){return hulk_num(tan(x.num));}
static HulkValue func_sqrt(HulkValue x){return hulk_num(sqrt(x.num));}
static HulkValue func_exp(HulkValue x){return hulk_num(exp(x.num));}
static HulkValue func_log(HulkValue x,HulkValue y){return hulk_num(log(x.num)/log(y.num));}
static HulkValue func_rand(){return hulk_num((double)rand()/RAND_MAX);}
static HulkValue hulk_repeat(HulkValue a,HulkValue b) {
    char buf[4096]; buf[0]=0;
    if(a.type==HULK_STR) strcat(buf,a.str?a.str:"");
    else{char tmp[64];sprintf(tmp,"%g",a.num);strcat(buf,tmp);}
    strcat(buf," ");
    if(b.type==HULK_STR) strcat(buf,b.str?b.str:"");
    else{char tmp[64];sprintf(tmp,"%g",b.num);strcat(buf,tmp);}
    return hulk_str(buf);
}
)";

//=============================================================================
// CCodeGenerator implementation
//=============================================================================

std::string CCodeGenerator::newTemp() { return "_t" + std::to_string(tempCounter++); }
std::string CCodeGenerator::newLabel(const std::string& p) { return p + std::to_string(labelCounter++); }

std::string CCodeGenerator::emitValueResult(const std::string& expr) {
    resultVar = newTemp();
    out << "    HulkValue " << resultVar << " = " << expr << ";\n";
    return resultVar;
}

std::string CCodeGenerator::escapeString(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '"') r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else if (c == '\t') r += "\\t";
        else r += c;
    }
    return r;
}

void CCodeGenerator::visit(NumberLiteralNode* n) {
    std::ostringstream oss; oss.precision(17);
    oss << "hulk_num(" << n->value << ")";
    emitValueResult(oss.str());
}

void CCodeGenerator::visit(StringLiteralNode* n) {
    emitValueResult("hulk_str(\"" + escapeString(n->value) + "\")");
}

void CCodeGenerator::visit(BoolLiteralNode* n) {
    emitValueResult(n->value ? "hulk_bool(1)" : "hulk_bool(0)");
}

void CCodeGenerator::visit(NullLiteralNode*) {
    emitValueResult("hulk_nul()");
}

void CCodeGenerator::visit(VectorLiteralNode* n) {
    std::string vec = newTemp();
    out << "    HulkVectorData* " << vec << " = hulk_vec_new();\n";
    if (n->isComprehension) {
        std::string lbl = newLabel("comp");
        n->comprehensionIterable->accept(*this);
        std::string iter = resultVar;
        out << "    { HulkVectorData* _" << lbl << " = (HulkVectorData*)" << iter << ".obj;\n";
        out << "    for (int _" << lbl << "=0; _" << lbl << "< _" << lbl << "->size; _" << lbl << "++) {\n";
        out << "        HulkValue " << n->comprehensionVar << " = _" << lbl << "->data[_" << lbl << "];\n";
        n->comprehensionExpr->accept(*this);
        out << "        hulk_vec_push(" << vec << ", " << resultVar << ");\n";
        out << "    } }\n";
    } else {
        for (auto& e : n->elements) {
            e->accept(*this);
            out << "    hulk_vec_push(" << vec << ", " << resultVar << ");\n";
        }
    }
    resultVar = newTemp();
    out << "    HulkValue " << resultVar << " = hulk_obj(" << vec << ");\n";
    out << "    " << resultVar << ".type = HULK_VEC;\n";
}

void CCodeGenerator::visit(IndexAccessNode* n) {
    n->object->accept(*this); std::string obj = resultVar;
    n->index->accept(*this); std::string idx = resultVar;
    emitValueResult("hulk_vec_get((HulkVectorData*)" + obj + ".obj, (int)" + idx + ".num)");
}

void CCodeGenerator::visit(IndexAssignNode* n) {
    n->object->accept(*this); std::string obj = resultVar;
    n->index->accept(*this); std::string idx = resultVar;
    n->value->accept(*this); std::string val = resultVar;
    out << "    hulk_vec_set((HulkVectorData*)" << obj << ".obj, (int)" << idx << ".num, " << val << ");\n";
    resultVar = val;
}

void CCodeGenerator::visit(VariableNode* n) {
    if (n->name == "PI") { emitValueResult("hulk_num(3.141592653589793)"); return; }
    if (n->name == "E") { emitValueResult("hulk_num(2.718281828459045)"); return; }
    if (n->name == "self") { resultVar = "_self"; return; }
    if (n->name == "base" && inMethod) { resultVar = "_base"; return; }
    resultVar = n->name;
}

void CCodeGenerator::visit(BinaryOpNode* n) {
    n->left->accept(*this); std::string left = resultVar;
    n->right->accept(*this); std::string right = resultVar;
    const std::string& o = n->op;
    if (o == "+") emitValueResult("hulk_add(" + left + "," + right + ")");
    else if (o == "-") emitValueResult("hulk_sub(" + left + "," + right + ")");
    else if (o == "*") emitValueResult("hulk_mul(" + left + "," + right + ")");
    else if (o == "/") emitValueResult("hulk_div(" + left + "," + right + ")");
    else if (o == "^") emitValueResult("hulk_pow(" + left + "," + right + ")");
    else if (o == "%") emitValueResult("hulk_mod(" + left + "," + right + ")");
    else if (o == "==") emitValueResult("hulk_eq(" + left + "," + right + ")");
    else if (o == "!=") emitValueResult("hulk_neq(" + left + "," + right + ")");
    else if (o == "<") emitValueResult("hulk_lt(" + left + "," + right + ")");
    else if (o == ">") emitValueResult("hulk_gt(" + left + "," + right + ")");
    else if (o == "<=") emitValueResult("hulk_le(" + left + "," + right + ")");
    else if (o == ">=") emitValueResult("hulk_ge(" + left + "," + right + ")");
    else if (o == "&") emitValueResult("hulk_and(" + left + "," + right + ")");
    else if (o == "|") emitValueResult("hulk_or(" + left + "," + right + ")");
    else if (o == "@") emitValueResult("hulk_add(" + left + "," + right + ")");
    else if (o == "@@") emitValueResult("hulk_repeat(" + left + "," + right + ")");
    else emitValueResult("hulk_nul()");
}

void CCodeGenerator::visit(UnaryOpNode* n) {
    n->operand->accept(*this);
    if (n->op == "-") emitValueResult("hulk_neg(" + resultVar + ")");
    else if (n->op == "!") emitValueResult("hulk_not(" + resultVar + ")");
}

void CCodeGenerator::visit(LetNode* n) {
    std::string br = newTemp();
    out << "    HulkValue " << br << " = hulk_nul();\n";
    out << "    {\n";
    for (auto& v : n->vars) {
        if (v.init) {
            v.init->accept(*this);
            out << "    HulkValue " << v.name << " = " << resultVar << ";\n";
        } else {
            out << "    HulkValue " << v.name << " = hulk_nul();\n";
        }
    }
    n->body->accept(*this);
    out << "    " << br << " = " << resultVar << ";\n";
    out << "    }\n";
    resultVar = br;
}

void CCodeGenerator::visit(IfNode* n) {
    n->cond->accept(*this); std::string cond = resultVar;
    std::string ifResult = newTemp();
    out << "    HulkValue " << ifResult << " = hulk_nul();\n";
    out << "    if (hulk_truthy(" << cond << ")) {\n";
    n->thenExpr->accept(*this);
    out << "        " << ifResult << " = " << resultVar << ";\n";
    if (n->elseExpr) {
        out << "    } else {\n";
        n->elseExpr->accept(*this);
        out << "        " << ifResult << " = " << resultVar << ";\n";
    }
    out << "    }\n";
    resultVar = ifResult;
}

void CCodeGenerator::visit(WhileNode* n) {
    std::string lbl = newLabel("w");
    std::string wRes = newTemp();
    out << "    HulkValue " << wRes << " = hulk_nul();\n";
    out << "    " << lbl << "_cond:;\n";
    n->cond->accept(*this);
    out << "    if (!hulk_truthy(" << resultVar << ")) goto " << lbl << "_end;\n";
    n->body->accept(*this);
    out << "    " << wRes << " = " << resultVar << ";\n";
    out << "    goto " << lbl << "_cond;\n";
    out << "    " << lbl << "_end:;\n";
    resultVar = wRes;
}

void CCodeGenerator::visit(ForNode* n) {
    std::string fRes = newTemp();
    std::string lbl = newLabel("f");
    out << "    HulkValue " << fRes << " = hulk_nul();\n";
    n->iterable->accept(*this);
    std::string iter = resultVar;
    out << "    {\n";
    out << "        HulkVectorData* _" << lbl << "_v = (HulkVectorData*)" << iter << ".obj;\n";
    out << "        for (int _" << lbl << "=0; _" << lbl << "< _" << lbl << "_v->size; _" << lbl << "++) {\n";
    out << "            HulkValue " << n->varName << " = _" << lbl << "_v->data[_" << lbl << "];\n";
    n->body->accept(*this);
    out << "            " << fRes << " = " << resultVar << ";\n";
    out << "        }\n";
    out << "    }\n";
    resultVar = fRes;
}

void CCodeGenerator::visit(BlockNode* n) {
    std::string br = newTemp();
    out << "    HulkValue " << br << " = hulk_nul();\n";
    out << "    {\n";
    for (auto& e : n->exprs) {
        e->accept(*this);
    }
    out << "    " << br << " = " << resultVar << ";\n";
    out << "    }\n";
    resultVar = br;
}

void CCodeGenerator::visit(AssignmentNode* n) {
    n->value->accept(*this);
    out << "    " << n->name << " = " << resultVar << ";\n";
}

void CCodeGenerator::visit(PrintNode* n) {
    n->expr->accept(*this);
    out << "    hulk_print_val(" << resultVar << "); printf(\"\\n\");\n";
}

void CCodeGenerator::visit(FunctionCallNode* n) {
    std::vector<std::string> argVars;
    for (auto& a : n->args) {
        a->accept(*this);
        argVars.push_back(resultVar);
    }

    if (n->name == "base") {
        if (!currentMethodName.empty() && typesByName.count(currentTypeName)) {
            std::string parent = typesByName[currentTypeName]->parentName;
            if (!parent.empty() && parent != "Object") {
                std::string args = "_self";
                for (auto& v : argVars) args += ", " + v;
                emitValueResult("mtd_" + parent + "_" + currentMethodName + "(" + args + ")");
                return;
            }
        }
        emitValueResult("hulk_nul()");
        return;
    }

    if (n->name == "range") {
        resultVar = newTemp();
        out << "    HulkValue " << resultVar << ";\n";
        out << "    {\n";
        out << "        HulkRange* _r = hulk_range(" << argVars[0] << ".num, " << argVars[1] << ".num);\n";
        out << "        HulkVectorData* _v = hulk_vec_new();\n";
        out << "        while(hulk_range_has(_r)) { hulk_vec_push(_v, hulk_num(hulk_range_val(_r))); _r->c++; }\n";
        out << "        " << resultVar << " = hulk_obj(_v);\n";
        out << "        " << resultVar << ".type = HULK_VEC;\n";
        out << "    }\n";
    } else if (n->name == "sin" || n->name == "cos" || n->name == "tan" || n->name == "sqrt" || n->name == "exp") {
        std::string a; for (auto& v : argVars) { if (!a.empty()) a += ","; a += v; }
        emitValueResult("func_" + n->name + "(" + a + ")");
    } else if (n->name == "log") {
        std::string a; for (auto& v : argVars) { if (!a.empty()) a += ","; a += v; }
        emitValueResult("func_log(" + a + ")");
    } else if (n->name == "rand") {
        emitValueResult("func_rand()");
    } else {
        std::string a; for (auto& v : argVars) { if (!a.empty()) a += ","; a += v; }
        emitValueResult("func_" + n->name + "(" + a + ")");
    }
}

void CCodeGenerator::visit(MethodCallNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    if (n->method == "size") {
        resultVar = newTemp();
        out << "    HulkValue " << resultVar << " = hulk_num(" << obj << ".type == HULK_VEC ? (double)hulk_vec_len((HulkVectorData*)" << obj << ".obj) : 0.0);\n";
        return;
    }
    std::string args = obj;
    for (auto& a : n->args) {
        args += ", ";
        a->accept(*this);
        args += resultVar;
    }
    int mi = -1;
    auto it = methodIndices.find(n->method);
    if (it != methodIndices.end()) mi = it->second;
    if (mi >= 0) {
        std::string fnType = "HulkValue(*)(HulkValue";
        for (size_t i = 0; i < n->args.size(); i++) fnType += ", HulkValue";
        fnType += ")";
        resultVar = newTemp();
        out << "    HulkValue " << resultVar << " = ((" << fnType << ")((HulkObject*)" << obj << ".obj)->vtable[" << mi << "])(" << args << ");\n";
    } else {
        emitValueResult("hulk_nul()");
    }
}

void CCodeGenerator::visit(FunctionDefNode* n) {
    out << "HulkValue func_" << n->name << "(";
    bool first = true;
    for (auto& p : n->params) {
        if (!first) out << ", "; first = false;
        out << "HulkValue " << p.name;
    }
    out << ") {\n";
    n->body->accept(*this);
    out << "    return " << resultVar << ";\n";
    out << "}\n\n";
}

void CCodeGenerator::visit(MethodDefNode* n) {
    out << "HulkValue mtd_" << currentTypeName << "_" << n->name << "(HulkValue _self";
    for (auto& p : n->params) {
        out << ", HulkValue " << p.name;
    }
    out << ") {\n";
    bool savedInMethod = inMethod;
    std::string savedMethodName = currentMethodName;
    inMethod = true;
    currentMethodName = n->name;
    n->body->accept(*this);
    inMethod = savedInMethod;
    currentMethodName = savedMethodName;
    out << "    return " << resultVar << ";\n";
    out << "}\n\n";
}

int CCodeGenerator::resolveAttrIndex(const std::string& attr) {
    for (auto& p : typesByName) {
        TypeDefNode* td = p.second;
        int idx = 0;
        for (auto& ta : td->typeArgs) { if (ta.name == attr) return idx; idx++; }
        for (auto& a : td->attributes) { if (a.name == attr) return idx; idx++; }
    }
    return 0;
}

std::vector<CCodeGenerator::AttrSlot> CCodeGenerator::getAttrLayout(const std::string& typeName) {
    std::vector<AttrSlot> result;
    std::vector<TypeDefNode*> chain;
    // Build chain from base to derived
    std::string cur = typeName;
    while (typesByName.count(cur)) {
        chain.insert(chain.begin(), typesByName[cur]);
        cur = typesByName[cur]->parentName;
        if (cur == "Object" || cur.empty()) break;
    }
    for (auto* td : chain) {
        for (auto& ta : td->typeArgs)
            result.push_back({ta.name, td->name});
        for (auto& a : td->attributes)
            result.push_back({a.name, td->name});
    }
    return result;
}

int CCodeGenerator::computeAttrIndex(const std::string& typeName, const std::string& attrName) {
    auto layout = getAttrLayout(typeName);
    for (size_t i = 0; i < layout.size(); i++)
        if (layout[i].name == attrName) return (int)i;
    return 0;
}

void CCodeGenerator::visit(TypeDefNode* n) {
    std::string tn = n->name;
    if (declaredTypes.count(tn)) return;
    declaredTypes.insert(tn);
    typeTagMap[tn] = nextTypeTag++;
    int parentTag = -1;
    if (n->parentName != "Object" && typeTagMap.count(n->parentName))
        parentTag = typeTagMap[n->parentName];

    // Constructor - walk inheritance chain for proper attr layout
    auto layout = getAttrLayout(tn);
    out << "HulkValue " << tn << "_new(";
    bool first = true;
    for (auto& ta : n->typeArgs) {
        if (!first) out << ", "; first = false;
        out << "HulkValue " << ta.name;
    }
    out << ") {\n";
    out << "    HulkObject* _o = (HulkObject*)hulk_alloc(" << typeTagMap[tn]
        << ", (void**)vt_" << tn << ", " << (int)layout.size() << ");\n";
    for (size_t i = 0; i < layout.size(); i++) {
        // Find the init expression for this slot
        const std::string& aname = layout[i].name;
        const std::string& atype = layout[i].typeName;
        TypeDefNode* td = typesByName[atype];
        bool found = false;
        // Check type args (constructor params)
        for (auto& ta : td->typeArgs) {
            if (ta.name == aname) {
                out << "    hulk_setattr(hulk_obj(_o), " << i << ", " << aname << ");\n";
                found = true; break;
            }
        }
        if (found) continue;
        // Check attributes
        for (auto& a : td->attributes) {
            if (a.name == aname) {
                if (a.init) {
                    a.init->accept(*this);
                    out << "    hulk_setattr(hulk_obj(_o), " << i << ", " << resultVar << ");\n";
                }
                found = true; break;
            }
        }
        if (!found) {
            out << "    hulk_setattr(hulk_obj(_o), " << i << ", hulk_nul());\n";
        }
    }
    out << "    return hulk_obj(_o);\n";
    out << "}\n\n";

    // Vtable: all global methods at correct positions, inherit from parent chain
    out << "void* vt_" << tn << "[] = {";
    for (auto& mn : allMethodNamesList) {
        std::string impl = resolveMethodImpl(tn, mn);
        if (!impl.empty())
            out << "(void*)mtd_" << impl << "_" << mn << ",";
        else
            out << "0,";
    }
    out << "};\n\n";

    typeRegistrations.push_back("    _hulk_initType(" + std::to_string(typeTagMap[tn]) + ", " + std::to_string(parentTag) + ");");

    std::string prev = currentTypeName;
    currentTypeName = tn;
    for (auto& m : n->methods) m->accept(*this);
    currentTypeName = prev;
}

void CCodeGenerator::visit(NewNode* n) {
    std::string args;
    bool first = true;
    for (auto& a : n->args) {
        if (!first) args += ", "; first = false;
        a->accept(*this);
        args += resultVar;
    }
    emitValueResult(n->typeName + "_new(" + args + ")");
}

void CCodeGenerator::visit(NewArrayNode* n) {
    n->size->accept(*this);
    std::string sz = resultVar;
    std::string a = newTemp();
    out << "    HulkVectorData* " << a << " = hulk_vec_new();\n";
    out << "    for (int _" << a << "=0; _" << a << "<(int)" << sz << ".num; _" << a << "++) {\n";
    if (n->initExpr) {
        out << "        HulkValue " << n->initVar << " = hulk_num(_" << a << ");\n";
        n->initExpr->accept(*this);
        out << "        hulk_vec_push(" << a << ", " << resultVar << ");\n";
    } else {
        out << "        hulk_vec_push(" << a << ", hulk_nul());\n";
    }
    out << "    }\n";
    resultVar = newTemp();
    out << "    HulkValue " << resultVar << " = hulk_obj(" << a << ");\n";
    out << "    " << resultVar << ".type = HULK_VEC;\n";
}

void CCodeGenerator::visit(IsNode* n) {
    n->expr->accept(*this);
    int tag = typeTagMap.count(n->typeName) ? typeTagMap[n->typeName] : -1;
    emitValueResult("hulk_bool(hulk_is_type(" + resultVar + ", " + std::to_string(tag) + "))");
}

void CCodeGenerator::visit(AsNode* n) {
    n->expr->accept(*this);
    int tag = typeTagMap.count(n->typeName) ? typeTagMap[n->typeName] : -1;
    std::string ar = newTemp();
    out << "    HulkValue " << ar << " = " << resultVar << ";\n";
    out << "    if (!hulk_is_type(" << ar << ", " << tag << ")) { fprintf(stderr, \"Runtime: invalid cast to " << n->typeName << "\\n\"); exit(1); }\n";
    resultVar = ar;
}

void CCodeGenerator::visit(AttributeAccessNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    std::string ctx = (!currentTypeName.empty()) ? currentTypeName : "Object";
    int idx = computeAttrIndex(ctx, n->attr);
    resultVar = newTemp();
    out << "    HulkValue " << resultVar << " = hulk_getattr(" << obj << ", " << idx << ");\n";
}

void CCodeGenerator::visit(AttributeAssignNode* n) {
    n->object->accept(*this);
    std::string obj = resultVar;
    n->value->accept(*this);
    std::string val = resultVar;
    std::string ctx = (!currentTypeName.empty()) ? currentTypeName : "Object";
    int idx = computeAttrIndex(ctx, n->attr);
    out << "    hulk_setattr(" << obj << ", " << idx << ", " << val << ");\n";
    resultVar = val;
}

// Walk inheritance chain to find which type actually implements a given method
std::string CCodeGenerator::resolveMethodImpl(const std::string& typeName, const std::string& methodName) {
    auto it = typesByName.find(typeName);
    if (it == typesByName.end()) return "";
    TypeDefNode* td = it->second;
    for (auto& m : td->methods)
        if (m->name == methodName)
            return typeName;
    if (td->parentName != "Object" && !td->parentName.empty())
        return resolveMethodImpl(td->parentName, methodName);
    return "";
}

void CCodeGenerator::visit(ProgramNode* n) {
    // Build maps
    for (auto& t : n->types) typesByName[t->name] = t.get();

    std::set<std::string> allMethodNamesSet;
    for (auto& t : n->types)
        for (auto& m : t->methods)
            allMethodNamesSet.insert(m->name);
    allMethodNamesList.clear();
    int mi = 0;
    for (auto& mn : allMethodNamesSet) {
        methodIndices[mn] = mi++;
        allMethodNamesList.push_back(mn);
    }

    typeTagMap["Object"] = nextTypeTag++;
    for (auto& t : n->types)
        if (!typeTagMap.count(t->name))
            typeTagMap[t->name] = nextTypeTag++;

    // Build signatures
    for (auto& func : n->functions) {
        std::string sig = "HulkValue func_" + func->name + "(";
        bool first = true;
        for (auto& p : func->params) {
            if (!first) sig += ", "; first = false;
            sig += "HulkValue " + p.name;
        }
        sig += ");";
        functionSigs.push_back(sig);
    }
    for (auto& t : n->types) {
        for (auto& m : t->methods) {
            std::string sig = "HulkValue mtd_" + t->name + "_" + m->name + "(HulkValue _self";
            for (auto& p : m->params) {
                sig += ", HulkValue " + p.name;
            }
            sig += ");";
            functionSigs.push_back(sig);
        }
        std::string vs = "extern void* vt_" + t->name + "[];";
        functionSigs.push_back(vs);

        std::string cs = "HulkValue " + t->name + "_new(";
        bool first = true;
        for (auto& ta : t->typeArgs) {
            if (!first) cs += ", "; first = false;
            cs += "HulkValue " + ta.name;
        }
        cs += ");";
        functionSigs.push_back(cs);
    }

    // Emit header: runtime + signatures
    header << RUNTIME << "\n";
    for (auto& sig : functionSigs) header << sig << "\n";
    header << "\n";

    // Generate function bodies
    for (auto& f : n->functions) f->accept(*this);
    for (auto& t : n->types) t->accept(*this);

    // Main - write into out, then wrap in main
    std::string mainBody;
    if (n->main) {
        std::ostringstream savedOut;
        savedOut << out.str();
        out.str(""); out.clear();
        n->main->accept(*this);
        mainBody = out.str();
        out.str(""); out.clear();
        out << savedOut.str();
    }
    footer << "int main() {\n";
    for (auto& reg : typeRegistrations) footer << reg << "\n";
    footer << mainBody;
    footer << "    return 0;\n";
    footer << "}\n";
}

std::string CCodeGenerator::generate(ProgramNode* program, const std::string& outputPath) {
    tempCounter = 0; labelCounter = 0; nextTypeTag = 0;
    declaredFunctions.clear(); declaredTypes.clear(); functionSigs.clear();
    typeRegistrations.clear(); typeTagMap.clear(); methodIndices.clear();
    allMethodNamesList.clear();
    typesByName.clear(); currentTypeName.clear(); inMethod = false;
    header.str(""); header.clear(); out.str(""); out.clear(); footer.str(""); footer.clear();

    program->accept(*this);

    std::string fullSource = header.str() + "\n" + out.str() + "\n" + footer.str();
    std::ofstream f(outputPath);
    f << fullSource; f.close();
    return fullSource;
}
