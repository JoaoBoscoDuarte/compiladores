#include <sys/resource.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "fun_ast.hpp"
#include "fun_codegen.hpp"
#include "fun_desugar.hpp"
#include "fun_lexer.hpp"
#include "fun_parser.hpp"
#include "fun_semantic.hpp"

// The interpreter recurses on the C++ stack, so deeply recursive Fun programs
// (that run fine as assembly) would overflow the default 8 MB stack. Raise
// the soft limit (up to 1 GB, or the hard limit) and re-execute once; after
// the re-exec the limit is already high, so this does not loop.
static void ensure_big_stack(char* const argv[]) {
    const rlim_t want = rlim_t(1) << 30;
    struct rlimit rl;
    if (getrlimit(RLIMIT_STACK, &rl) != 0 || rl.rlim_cur == RLIM_INFINITY || rl.rlim_cur >= want) {
        return;
    }
    rlim_t novo = (rl.rlim_max == RLIM_INFINITY || rl.rlim_max >= want) ? want : rl.rlim_max;
    if (novo > rl.rlim_cur) {
        rl.rlim_cur = novo;
        if (setrlimit(RLIMIT_STACK, &rl) == 0) {
            execv("/proc/self/exe", argv);
        }
    }
}

static bool read_file(const std::string& path, std::string& content) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Unable to open file " << path << std::endl;
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    content = buffer.str();
    return true;
}

static void print_usage(const char* prog) {
    std::cerr << "Uso: " << prog << " [opcoes] <arquivo.fun>\n"
              << "Opcoes (combinaveis; sem opcoes equivale a --asm):\n"
              << "  --tokens  imprime a sequencia de tokens\n"
              << "  --tree    imprime a arvore sintatica (variaveis globais, funcoes e bloco main, apos o desacucaramento)\n"
              << "  --eval    executa o programa e imprime o valor retornado\n"
              << "  --asm     gera o assembly x86-64 em asm/<nome>.s\n";
}

int main(int argc, char const* argv[]) {
    bool opt_tokens = false, opt_tree = false, opt_eval = false, opt_asm = false;
    std::string input_path;

    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--tokens") == 0) opt_tokens = true;
        else if (std::strcmp(argv[i], "--tree") == 0) opt_tree = true;
        else if (std::strcmp(argv[i], "--eval") == 0) opt_eval = true;
        else if (std::strcmp(argv[i], "--asm") == 0) opt_asm = true;
        else if (argv[i][0] == '-' && argv[i][1] == '-') {
            std::cerr << "Error: opcao desconhecida " << argv[i] << std::endl;
            print_usage(argv[0]);
            return 1;
        } else if (input_path.empty()) {
            input_path = argv[i];
        } else {
            std::cerr << "Error: mais de um arquivo especificado" << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }

    if (input_path.empty()) {
        std::cerr << "Error: No file specified" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    if (!opt_tokens && !opt_tree && !opt_eval && !opt_asm) {
        opt_asm = true;
    }

    if (opt_eval) {
        ensure_big_stack(const_cast<char* const*>(argv));
    }

    std::string source;
    if (!read_file(input_path, source)) {
        return 1;
    }

    // Analise lexica.
    std::vector<Token> tokens;
    LexError lex_error;
    if (!tokenize(source, tokens, lex_error)) {
        std::cerr << "Erro lexico na posicao " << lex_error.posicao
                  << ": caractere inesperado '" << lex_error.caractere << "'" << std::endl;
        return 1;
    }

    if (opt_tokens) {
        std::cout << "-- tokens --" << std::endl;
        for (const Token& tok : tokens) {
            std::cout << "<" << token_type_name(tok.tipo) << ", \"" << tok.lexema
                      << "\", " << tok.posicao << ">" << std::endl;
        }
    }

    // Analise sintatica.
    Programa programa;
    SyntaxError syntax_error;
    if (!parse(tokens, programa, syntax_error)) {
        std::cerr << "Erro sintatico na posicao " << syntax_error.posicao
                  << ": " << syntax_error.mensagem << std::endl;
        return 1;
    }

    // Analise semantica: nomes declarados antes do uso, chamadas com a aridade certa.
    SemanticError semantic_error;
    if (!check_program(programa, semantic_error)) {
        std::cerr << "Erro semantico na posicao " << semantic_error.posicao
                  << ": " << semantic_error.mensagem << std::endl;
        return 1;
    }

    // Transformacoes sintaticas (acucar sintatico): daqui em diante a arvore
    // so tem os nos do nucleo da linguagem.
    desugar(programa);

    if (opt_tree) {
        std::cout << "-- arvore (apos desacucaramento) --" << std::endl;
        for (const Declaracao& d : programa.declaracoes) {
            if (d.fun) {
                d.fun->print(std::cout);
            } else {
                std::cout << d.var.to_string() << std::endl;
            }
        }
        std::cout << "main {" << std::endl;
        for (const auto& cmd : programa.comandos) {
            cmd->print(std::cout, 2);
        }
        std::cout << "  return " << programa.exp_final->to_string() << ";" << std::endl;
        std::cout << "}" << std::endl;
    }

    // Interpretacao.
    if (opt_eval) {
        std::cout << "-- resultado --" << std::endl;
        try {
            std::unordered_map<std::string, const FunDecl*> funcs;
            for (const Declaracao& d : programa.declaracoes) {
                if (d.fun) funcs[d.fun->nome] = d.fun.get();
            }
            Env globais;
            Arrs arr_globais;
            Ctx ctx{funcs, globais, nullptr, arr_globais, nullptr};
            for (const Declaracao& d : programa.declaracoes) {
                if (d.fun) continue;
                if (d.var.array()) {
                    arr_globais[d.var.nome].assign(static_cast<size_t>(d.var.tam), 0);
                } else {
                    ctx.set(d.var.nome, d.var.exp->eval(ctx));
                }
            }
            for (const auto& cmd : programa.comandos) {
                cmd->exec(ctx);
            }
            std::cout << programa.exp_final->eval(ctx) << std::endl;
        } catch (const ErroLimite& e) {
            std::cerr << "Erro de execucao: " << e.what() << std::endl;
            return 2; // same exit status as the generated code
        } catch (const std::runtime_error& e) {
            std::cerr << "Erro de execucao: " << e.what() << std::endl;
            return 1;
        }
    }

    // Geracao de codigo.
    if (opt_asm) {
        std::string output_path;
        if (!generate_assembly_file(input_path, programa, output_path)) {
            return 1;
        }
        std::cout << "Successfully generated: " << output_path << std::endl;
    }

    return 0;
}
