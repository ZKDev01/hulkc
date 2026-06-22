#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include "Lexer.hpp"
#include "parser/Parser.hpp"
#include "ast/AST.hpp"
#include "ast/Visitor.hpp"
#include "semantic/SymbolTable.hpp"
#include "semantic/TypeChecker.hpp"
#include "semantic/TypeInference.hpp"
#include "codegen/CodeGenerator.hpp"
#include "codegen/CCodeGenerator.hpp"
#include "vm/VM.hpp"

#define VERSION "1.0.0"

enum class Phase { LEXER, PARSER, SEMANTIC, CODEGEN, RUN, OUTPUT };

void printHelp() {
    std::cout << "HULK Compiler - Ver " << VERSION << "\n\n";
    std::cout << "USO: ./hulk <archivo.hulk>\n\n";
    std::cout << "OPCIONES:\n";
    std::cout << "  (default)   Compila a ./output via C codegen + gcc\n";
    std::cout << "  --run       Compila y ejecuta con la VM interna\n";
    std::cout << "  --lexer     Solo analisis lexico (imprime tokens)\n";
    std::cout << "  --parser    Lexer + Parser (imprime AST)\n";
    std::cout << "  --semantic  Hasta analisis semantico\n";
    std::cout << "  --codegen   Genera codigo BANNER\n";
    std::cout << "  --help      Muestra esta ayuda\n";
}

Phase parsePhase(const std::string &arg) {
    if (arg == "--lexer") return Phase::LEXER;
    if (arg == "--parser") return Phase::PARSER;
    if (arg == "--semantic") return Phase::SEMANTIC;
    if (arg == "--codegen") return Phase::CODEGEN;
    if (arg == "--run") return Phase::RUN;
    return Phase::OUTPUT;
}

void printAST(ASTNode* node, int indent = 0) {
    if (!node) return;
    std::string prefix(indent * 2, ' ');
    switch (node->getType()) {
        case ASTNodeType::NumberLiteral: {
            auto* n = dynamic_cast<NumberLiteralNode*>(node);
            std::cout << prefix << "Number(" << n->value << ")\n"; break;
        }
        case ASTNodeType::StringLiteral: {
            auto* s = dynamic_cast<StringLiteralNode*>(node);
            std::cout << prefix << "String(\"" << s->value << "\")\n"; break;
        }
        case ASTNodeType::BoolLiteral: {
            auto* b = dynamic_cast<BoolLiteralNode*>(node);
            std::cout << prefix << "Bool(" << (b->value ? "true" : "false") << ")\n"; break;
        }
        case ASTNodeType::NullLiteral: {
            std::cout << prefix << "Null\n"; break;
        }
        case ASTNodeType::VectorLiteral: {
            auto* v = dynamic_cast<VectorLiteralNode*>(node);
            if (v->isComprehension) {
                std::cout << prefix << "VectorComprehension(" << v->comprehensionVar << ")\n";
                std::cout << prefix << "  expr:\n";
                printAST(v->comprehensionExpr.get(), indent + 2);
                std::cout << prefix << "  iterable:\n";
                printAST(v->comprehensionIterable.get(), indent + 2);
            } else {
                std::cout << prefix << "VectorLiteral\n";
                for (auto& e : v->elements) printAST(e.get(), indent + 1);
            }
            break;
        }
        case ASTNodeType::IndexAccess: {
            auto* i = dynamic_cast<IndexAccessNode*>(node);
            std::cout << prefix << "IndexAccess\n";
            std::cout << prefix << "  object:\n";
            printAST(i->object.get(), indent + 2);
            std::cout << prefix << "  index:\n";
            printAST(i->index.get(), indent + 2);
            break;
        }
        case ASTNodeType::IndexAssign: {
            auto* i = dynamic_cast<IndexAssignNode*>(node);
            std::cout << prefix << "IndexAssign\n";
            std::cout << prefix << "  object:\n";
            printAST(i->object.get(), indent + 2);
            std::cout << prefix << "  index:\n";
            printAST(i->index.get(), indent + 2);
            std::cout << prefix << "  value:\n";
            printAST(i->value.get(), indent + 2);
            break;
        }
        case ASTNodeType::Variable: {
            auto* v = dynamic_cast<VariableNode*>(node);
            std::cout << prefix << "Var(" << v->name << ")\n"; break;
        }
        case ASTNodeType::BinaryOp: {
            auto* b = dynamic_cast<BinaryOpNode*>(node);
            std::cout << prefix << "BinaryOp(" << b->op << ")\n";
            printAST(b->left.get(), indent + 1);
            printAST(b->right.get(), indent + 1);
            break;
        }
        case ASTNodeType::UnaryOp: {
            auto* u = dynamic_cast<UnaryOpNode*>(node);
            std::cout << prefix << "UnaryOp(" << u->op << ")\n";
            printAST(u->operand.get(), indent + 1);
            break;
        }
        case ASTNodeType::Let: {
            auto* l = dynamic_cast<LetNode*>(node);
            std::cout << prefix << "Let\n";
            for (auto& v : l->vars) {
                std::cout << prefix << "  var: " << v.name;
                if (!v.typeAnnotation.empty()) std::cout << " : " << v.typeAnnotation.toString();
                std::cout << "\n";
                printAST(v.init.get(), indent + 2);
            }
            std::cout << prefix << "  in:\n";
            printAST(l->body.get(), indent + 2);
            break;
        }
        case ASTNodeType::If: {
            auto* i = dynamic_cast<IfNode*>(node);
            std::cout << prefix << "If\n";
            std::cout << prefix << "  cond:\n";
            printAST(i->cond.get(), indent + 2);
            std::cout << prefix << "  then:\n";
            printAST(i->thenExpr.get(), indent + 2);
            std::cout << prefix << "  else:\n";
            printAST(i->elseExpr.get(), indent + 2);
            break;
        }
        case ASTNodeType::While: {
            auto* w = dynamic_cast<WhileNode*>(node);
            std::cout << prefix << "While\n";
            std::cout << prefix << "  cond:\n";
            printAST(w->cond.get(), indent + 2);
            std::cout << prefix << "  body:\n";
            printAST(w->body.get(), indent + 2);
            break;
        }
        case ASTNodeType::For: {
            auto* f = dynamic_cast<ForNode*>(node);
            std::cout << prefix << "For(" << f->varName << ")\n";
            std::cout << prefix << "  iterable:\n";
            printAST(f->iterable.get(), indent + 2);
            std::cout << prefix << "  body:\n";
            printAST(f->body.get(), indent + 2);
            break;
        }
        case ASTNodeType::Block: {
            auto* b = dynamic_cast<BlockNode*>(node);
            std::cout << prefix << "Block\n";
            for (auto& e : b->exprs) printAST(e.get(), indent + 1);
            break;
        }
        case ASTNodeType::Assignment: {
            auto* a = dynamic_cast<AssignmentNode*>(node);
            std::cout << prefix << (a->destructive ? "AssignD" : "Assign") << "(" << a->name << ")\n";
            printAST(a->value.get(), indent + 1);
            break;
        }
        case ASTNodeType::Print: {
            auto* p = dynamic_cast<PrintNode*>(node);
            std::cout << prefix << "Print\n";
            printAST(p->expr.get(), indent + 1);
            break;
        }
        case ASTNodeType::FunctionCall: {
            auto* f = dynamic_cast<FunctionCallNode*>(node);
            std::cout << prefix << "Call(" << f->name << ")\n";
            for (auto& a : f->args) printAST(a.get(), indent + 1);
            break;
        }
        case ASTNodeType::MethodCall: {
            auto* m = dynamic_cast<MethodCallNode*>(node);
            std::cout << prefix << "MethodCall(" << m->method << ")\n";
            std::cout << prefix << "  object:\n";
            printAST(m->object.get(), indent + 2);
            for (auto& a : m->args) printAST(a.get(), indent + 1);
            break;
        }
        case ASTNodeType::FunctionDef: {
            auto* f = dynamic_cast<FunctionDefNode*>(node);
            std::cout << prefix << "Function(" << f->name << ")\n";
            for (auto& p : f->params) {
                std::cout << prefix << "  param: " << p.name;
                if (!p.typeAnnotation.empty()) std::cout << " : " << p.typeAnnotation.toString();
                std::cout << "\n";
            }
            if (!f->returnTypeAnnotation.empty())
                std::cout << prefix << "  returns: " << f->returnTypeAnnotation.toString() << "\n";
            printAST(f->body.get(), indent + 2);
            break;
        }
        case ASTNodeType::MethodDef: {
            auto* m = dynamic_cast<MethodDefNode*>(node);
            std::cout << prefix << "Method(" << m->name << ")\n";
            for (auto& p : m->params) {
                std::cout << prefix << "  param: " << p.name;
                if (!p.typeAnnotation.empty()) std::cout << " : " << p.typeAnnotation.toString();
                std::cout << "\n";
            }
            if (!m->returnTypeAnnotation.empty())
                std::cout << prefix << "  returns: " << m->returnTypeAnnotation.toString() << "\n";
            printAST(m->body.get(), indent + 2);
            break;
        }
        case ASTNodeType::TypeDef: {
            auto* t = dynamic_cast<TypeDefNode*>(node);
            std::cout << prefix << "Type(" << t->name << ")";
            if (t->parentName != "Object") std::cout << " inherits " << t->parentName;
            std::cout << "\n";
            for (auto& ta : t->typeArgs) {
                std::cout << prefix << "  arg: " << ta.name;
                if (!ta.typeAnnotation.empty()) std::cout << " : " << ta.typeAnnotation.toString();
                std::cout << "\n";
            }
            for (auto& a : t->attributes) {
                std::cout << prefix << "  attr: " << a.name;
                if (!a.typeAnnotation.empty()) std::cout << " : " << a.typeAnnotation.toString();
                std::cout << "\n";
                printAST(a.init.get(), indent + 3);
            }
            for (auto& m : t->methods) printAST(m.get(), indent + 1);
            break;
        }
        case ASTNodeType::New: {
            auto* n = dynamic_cast<NewNode*>(node);
            std::cout << prefix << "New(" << n->typeName << ")\n";
            for (auto& a : n->args) printAST(a.get(), indent + 1);
            break;
        }
        case ASTNodeType::Is: {
            auto* i = dynamic_cast<IsNode*>(node);
            std::cout << prefix << "Is(" << i->typeName << ")\n";
            printAST(i->expr.get(), indent + 1);
            break;
        }
        case ASTNodeType::As: {
            auto* a = dynamic_cast<AsNode*>(node);
            std::cout << prefix << "As(" << a->typeName << ")\n";
            printAST(a->expr.get(), indent + 1);
            break;
        }
        case ASTNodeType::AttributeAccess: {
            auto* a = dynamic_cast<AttributeAccessNode*>(node);
            std::cout << prefix << "AttrAccess(" << a->attr << ")\n";
            printAST(a->object.get(), indent + 1);
            break;
        }
        case ASTNodeType::AttributeAssign: {
            auto* a = dynamic_cast<AttributeAssignNode*>(node);
            std::cout << prefix << "AttrAssign(" << a->attr << ")\n";
            printAST(a->object.get(), indent + 1);
            printAST(a->value.get(), indent + 1);
            break;
        }
        case ASTNodeType::Program: {
            auto* p = dynamic_cast<ProgramNode*>(node);
            std::cout << prefix << "Program\n";
            for (auto& f : p->functions) printAST(f.get(), indent + 1);
            for (auto& t : p->types) printAST(t.get(), indent + 1);
            std::cout << prefix << "main:\n";
            if (p->main) printAST(p->main.get(), indent + 1);
            break;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { std::cerr << "Error: Archivo no especificado\n\n"; printHelp(); return 1; }

    std::string inputFile;
    Phase phase = Phase::OUTPUT;
    bool showHelp = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg[0] != '-') inputFile = arg;
        else if (arg == "--help" || arg == "-h") showHelp = true;
        else if (arg == "--numeric-errors") { /* deprecated, kept for compat */ }
        else phase = parsePhase(arg);
    }

    if (showHelp) { printHelp(); return 0; }
    if (inputFile.empty()) { std::cerr << "Error: Archivo no especificado\n"; return 1; }

    std::ifstream input(inputFile);
    if (!input.is_open()) { std::cerr << "Error: No se pudo abrir: " << inputFile << "\n"; return 1; }

    std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    input.close();

    std::istringstream iss(source);
    Lexer lexer(iss);
    std::vector<Token> tokens;
    Token tok = lexer.getNextToken();
    while (tok.type != TokType::END_OF_FILE) {
        if (tok.type == TokType::TOKEN_ERROR) {
            std::cerr << "(" << tok.line << "," << tok.column << ") LEXICAL: unexpected character '" << tok.lexeme << "'\n";
            return 1;
        }
        tokens.push_back(tok);
        tok = lexer.getNextToken();
    }

    if (phase == Phase::LEXER) {
        std::cout << "=== LEXER ===\n";
        for (const auto& t : tokens) {
            std::cout << "Token(" << t.typeToString() << ", \"" << t.lexeme << "\", L" << t.line << ":" << t.column << ")\n";
        }
        std::cout << "Token(EOF)\n=== FIN ===\n";
        return 0;
    }

    Parser parser(tokens);
    auto ast = parser.parse();
    if (!ast || parser.hasErrors()) {
        for (const auto& e : parser.errors()) std::cerr << e << "\n";
        return 2;
    }

    if (phase == Phase::PARSER) {
        std::cout << "=== PARSER ===\n";
        printAST(ast.get());
        std::cout << "=== FIN ===\n";
        return 0;
    }

    // First pass: type inference for unannotated symbols
    {
        SymbolTable inferenceSymbols;
        inferenceSymbols.declareFunction({"sin",  {"Number"}, {{"Number"}}});
        inferenceSymbols.declareFunction({"cos",  {"Number"}, {{"Number"}}});
        inferenceSymbols.declareFunction({"tan",  {"Number"}, {{"Number"}}});
        inferenceSymbols.declareFunction({"sqrt", {"Number"}, {{"Number"}}});
        inferenceSymbols.declareFunction({"exp",  {"Number"}, {{"Number"}}});
        inferenceSymbols.declareFunction({"log",  {"Number"}, {{"Number"}, {"Number"}}});
        inferenceSymbols.declareFunction({"rand", {"Number"}, {}});
        inferenceSymbols.declareFunction({"range", {"Number"}, {{"Number"}, {"Number"}}});
        inferenceSymbols.declareFunction({"vector_get", {"Object"}, {{"Vector"}, {"Number"}}});
        inferenceSymbols.declareFunction({"vector_set", {"Void"}, {{"Vector"}, {"Number"}, {"Object"}}});

        inferenceSymbols.declareFunction({"vector_next", {"Boolean"}, {{"Vector"}}});
        inferenceSymbols.declareFunction({"vector_current", {"Object"}, {{"Vector"}}});
        TypeInference inferrer(inferenceSymbols);
        inferrer.infer(ast.get());
        if (inferrer.hasErrors()) {
            for (const auto& e : inferrer.errors()) std::cerr << e << "\n";
            return 3;
        }
    }

    TypeChecker checker;
    if (!checker.check(ast.get())) {
        for (const auto& e : checker.errors()) std::cerr << e << "\n";
        return 3;
    }


    if (phase == Phase::SEMANTIC) {
        std::cout << "=== SEMANTIC ===\nAnalisis semantico OK\n=== FIN ===\n";
        return 0;
    }

    if (phase == Phase::OUTPUT) {
        CCodeGenerator ccg;
        ccg.generate(ast.get(), "output.c");
        int ret = std::system("gcc -O2 -o output output.c -lm 2>nul");
        if (ret != 0) {
            std::cerr << "Warning: gcc not available, trying g++\n";
            ret = std::system("g++ -O2 -o output output.c -lm 2>nul");
        }
        return ret != 0 ? 1 : 0;
    }

    CodeGenerator codegen;
    std::string banner = codegen.generate(ast.get());

    if (phase == Phase::CODEGEN) {
        std::cout << banner;
        return 0;
    }

    BannerParser bp;
    auto prog = bp.parse(banner);
    if (!bp.errors().empty()) {
        std::cerr << "Errores BANNER:\n";
        for (const auto& e : bp.errors()) std::cerr << "  " << e << "\n";
        return 1;
    }

    VM vm;
    vm.load(prog);
    vm.run();

    return 0;
}
