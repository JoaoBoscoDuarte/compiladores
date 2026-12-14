#include "fun_codegen.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>

namespace {

// Esquema de traducao. O resultado de toda expressao termina em %rax, e nenhum
// registrador fica vivo atraves de uma subexpressao (valores intermediarios vao
// para a pilha), entao uma chamada de funcao pode aparecer em qualquer lugar.
//
//   Const:  mov $<valor>, %rax
//   Var:    mov var_<nome>, %rax        # global, um simbolo em .bss
//           mov <off>(%rbp), %rax       # local ou parametro da funcao
//
//   OpBin:  <codigo do operando esquerdo>
//           push %rax
//           <codigo do operando direito>
//           mov %rax, %rbx
//           pop %rax
//           <op> %rbx, %rax             # add, sub, imul, or cqo + idiv
//
//   A < B (tambem '>' com setg, '==' com setz); operando direito primeiro:
//           <codigo B>; push %rax; <codigo A>; pop %rbx
//           xor %rcx, %rcx; cmp %rbx, %rax; setl %cl; mov %rcx, %rax
//
//   Chamada f(a1, ..., an):
//           <codigo an>; push %rax      # argumentos empilhados do ultimo ao primeiro
//           ...
//           <codigo a1>; push %rax
//           call fun_f
//           add $8n, %rsp               # quem chamou remove os argumentos
//
//   Funcao com L locais (quadro, dos enderecos baixos para os altos):
//           local 0 .. local L-1  | %rbp salvo | endereco de retorno | param 0 .. n-1
//   entao o local i fica em 8*i(%rbp) e o parametro j em 8*L + 16 + 8*j(%rbp).
//           fun_f:
//             push %rbp
//             sub $8L, %rsp
//             mov %rsp, %rbp
//             <codigo de cada local, guardado em 8*i(%rbp)>
//             <codigo dos comandos>
//             <codigo da expressao de retorno>   # resultado em %rax
//             add $8L, %rsp
//             pop %rbp
//             ret
//
//   Nomes de funcoes e globais ganham o prefixo "fun_" / "var_" para um
//   identificador do programa nunca colidir com um rotulo ou simbolo do runtime
//   (buffer, sair, Lfim0...).
//
//   Arrays (Projeto Final). Um array global ocupa 8*N bytes em .bss; um local
//   ocupa N posicoes consecutivas do quadro (o elemento i de um array cuja
//   primeira posicao esta no deslocamento B fica em B + 8*i(%rbp)). O indice vai
//   para %rax e e checado antes de todo acesso:
//           cmp $0, %rax; jl erro_limite; cmp $N, %rax; jge erro_limite
//   (erro_limite, em runtime.s, imprime mensagem em stderr e sai com codigo 2).
//   ler a[i]:    <codigo i>; <checagem>; mov var_a(,%rax,8), %rax   # global
//                                        mov B(%rbp,%rax,8), %rax   # local
//   a[i] = e:    <codigo i>; <checagem>; push %rax; <codigo e>; pop %rbx
//                mov %rax, var_a(,%rbx,8)  /  mov %rax, B(%rbp,%rbx,8)
//   Um array local e zerado na entrada com "rep stosq".
//
//   if / while / atribuicao: mesmos esquemas da linguagem Cmd (rotulos Lfalso<n>,
//   Lfim<n>, Linicio<n>, um unico contador para o programa todo).
class Gerador {
public:
    explicit Gerador(std::ostream& out) : out_(out) {}

    void programa(const Programa& programa) {
        out_ << "#\n";
        out_ << "# modelo de saida para o compilador\n";
        out_ << "#\n";

        // Um .lcomm por variavel global (8 bytes, um inteiro de 64 bits).
        out_ << ".section .bss\n";
        for (const Declaracao& d : programa.declaracoes) {
            if (!d.fun) {
                out_ << "    .lcomm var_" << d.var.nome << ", " << 8 * (d.var.array() ? d.var.tam : 1) << "\n";
                if (d.var.array()) globais_[d.var.nome] = d.var.tam;
            }
        }

        out_ << "\n.section .text\n";
        out_ << ".globl _start\n";
        out_ << "_start:\n";

        // Os inicializadores globais rodam na ordem de declaracao (podem chamar
        // funcoes declaradas antes), depois o bloco main.
        for (const Declaracao& d : programa.declaracoes) {
            if (!d.fun && !d.var.array()) {
                out_ << "    # var " << d.var.nome << " = " << d.var.exp->to_string() << ";\n";
                exp(*d.var.exp);
                out_ << "    mov %rax, var_" << d.var.nome << "\n";
            }
        }
        bloco(programa.comandos);
        out_ << "    # return " << programa.exp_final->to_string() << ";\n";
        exp(*programa.exp_final);
        out_ << "    call imprime_num\n";
        out_ << "    call sair\n";

        for (const Declaracao& d : programa.declaracoes) {
            if (d.fun) funcao(*d.fun);
        }
        out_ << ".include \"x86-64-linux/runtime.s\"\n";
    }

private:
    std::ostream& out_;
    int rotulos_ = 0;
    // Nomes resolvidos para uma posicao do quadro na funcao sendo gerada
    // (nome -> deslocamento a partir de %rbp); vazio em _start.
    std::unordered_map<std::string, long> offsets_;
    // Arrays: tamanho de cada array global, e (deslocamento da primeira posicao,
    // tamanho) de cada array local da funcao sendo gerada.
    std::unordered_map<std::string, long long> globais_;
    std::unordered_map<std::string, std::pair<long, long long>> locais_arr_;

    // Indice em %rax -> checa 0 <= %rax < tam, senao pula para o erro do runtime.
    void checar(long long tam) {
        out_ << "    cmp $0, %rax\n";
        out_ << "    jl erro_limite\n";
        out_ << "    cmp $" << tam << ", %rax\n";
        out_ << "    jge erro_limite\n";
    }

    // Operando de endereco do elemento [%reg] do array `nome`; tambem emite a
    // checagem (o indice esta em %rax).
    std::string elemento(const std::string& nome, const char* reg) {
        auto l = locais_arr_.find(nome);
        if (l != locais_arr_.end()) {
            checar(l->second.second);
            return std::to_string(l->second.first) + "(%rbp,%" + reg + ",8)";
        }
        checar(globais_.at(nome));
        return "var_" + nome + "(,%" + reg + ",8)";
    }

    void ler(const std::string& nome) {
        auto it = offsets_.find(nome);
        if (it != offsets_.end()) {
            out_ << "    mov " << it->second << "(%rbp), %rax\n";
        } else {
            out_ << "    mov var_" << nome << ", %rax\n";
        }
    }

    void guardar(const std::string& nome) {
        auto it = offsets_.find(nome);
        if (it != offsets_.end()) {
            out_ << "    mov %rax, " << it->second << "(%rbp)\n";
        } else {
            out_ << "    mov %rax, var_" << nome << "\n";
        }
    }

    void exp(const Exp& e) {
        if (const Const* c = dynamic_cast<const Const*>(&e)) {
            out_ << "    mov $" << c->valor << ", %rax\n";
            return;
        }
        if (const VarRef* ref = dynamic_cast<const VarRef*>(&e)) {
            ler(ref->nome);
            return;
        }
        if (const Indice* ix = dynamic_cast<const Indice*>(&e)) {
            exp(*ix->idx);
            std::string end = elemento(ix->nome, "rax");
            out_ << "    mov " << end << ", %rax\n";
            return;
        }
        if (const Call* call = dynamic_cast<const Call*>(&e)) {
            for (size_t i = call->args.size(); i-- > 0;) {
                exp(*call->args[i]);
                out_ << "    push %rax\n";
            }
            out_ << "    call fun_" << call->nome << "\n";
            if (!call->args.empty()) {
                out_ << "    add $" << 8 * call->args.size() << ", %rsp\n";
            }
            return;
        }
        const OpBin* bin = dynamic_cast<const OpBin*>(&e);
        if (bin == nullptr) {
            return; // inalcancavel: Const, VarRef, Call e OpBin sao os unicos tipos de no
        }

        if (bin->op == '<' || bin->op == '>' || bin->op == '=') {
            exp(*bin->dir);
            out_ << "    push %rax\n";
            exp(*bin->esq);
            out_ << "    pop %rbx\n";
            out_ << "    xor %rcx, %rcx\n";
            out_ << "    cmp %rbx, %rax\n";
            out_ << (bin->op == '<' ? "    setl %cl\n" : bin->op == '>' ? "    setg %cl\n" : "    setz %cl\n");
            out_ << "    mov %rcx, %rax\n";
            return;
        }

        exp(*bin->esq);
        out_ << "    push %rax\n";
        exp(*bin->dir);
        out_ << "    mov %rax, %rbx\n";
        out_ << "    pop %rax\n";
        switch (bin->op) {
            case '+': out_ << "    add %rbx, %rax\n"; break;
            case '-': out_ << "    sub %rbx, %rax\n"; break;
            case '*': out_ << "    imul %rbx, %rax\n"; break;
            case '/':
                // idiv divide RDX:RAX pelo operando; cqo estende o sinal de RAX para RDX.
                out_ << "    cqo\n";
                out_ << "    idiv %rbx\n";
                break;
        }
    }

    // if E { C1 } else { C2 }          while E { C }
    //     <codigo E>                   Linicio<n>:
    //     cmp $0, %rax                     <codigo E>
    //     jz Lfalso<n>                     cmp $0, %rax
    //     <codigo C1>                      jz Lfim<n>
    //     jmp Lfim<n>                      <codigo C>
    // Lfalso<n>:                           jmp Linicio<n>
    //     <codigo C2>                  Lfim<n>:
    // Lfim<n>:
    void cmd(const Cmd& c) {
        if (const Atrib* atrib = dynamic_cast<const Atrib*>(&c)) {
            out_ << "    # " << atrib->nome << " = " << atrib->exp->to_string() << ";\n";
            exp(*atrib->exp);
            guardar(atrib->nome);
        } else if (const AtribIdx* ai = dynamic_cast<const AtribIdx*>(&c)) {
            out_ << "    # " << ai->nome << "[" << ai->idx->to_string() << "] = " << ai->exp->to_string() << ";\n";
            exp(*ai->idx);
            std::string end = elemento(ai->nome, "rbx");
            out_ << "    push %rax\n";
            exp(*ai->exp);
            out_ << "    pop %rbx\n";
            out_ << "    mov %rax, " << end << "\n";
        } else if (const If* cond = dynamic_cast<const If*>(&c)) {
            int n = rotulos_++;
            out_ << "    # if " << cond->cond->to_string() << "\n";
            exp(*cond->cond);
            out_ << "    cmp $0, %rax\n";
            out_ << "    jz Lfalso" << n << "\n";
            bloco(cond->entao);
            out_ << "    jmp Lfim" << n << "\n";
            out_ << "Lfalso" << n << ":\n";
            bloco(cond->senao);
            out_ << "Lfim" << n << ":\n";
        } else if (const While* loop = dynamic_cast<const While*>(&c)) {
            int n = rotulos_++;
            out_ << "Linicio" << n << ":\n";
            out_ << "    # while " << loop->cond->to_string() << "\n";
            exp(*loop->cond);
            out_ << "    cmp $0, %rax\n";
            out_ << "    jz Lfim" << n << "\n";
            bloco(loop->corpo);
            out_ << "    jmp Linicio" << n << "\n";
            out_ << "Lfim" << n << ":\n";
        }
    }

    void bloco(const Bloco& b) {
        for (const auto& c : b) cmd(*c);
    }

    void funcao(const FunDecl& f) {
        // Posicoes no quadro: 1 por local simples, N por array de N elementos.
        long locais = 0;
        for (const Decl& d : f.locais) locais += d.array() ? d.tam : 1;
        offsets_.clear();
        locais_arr_.clear();
        for (size_t j = 0; j < f.params.size(); j++) {
            offsets_[f.params[j].nome] = 8 * locais + 16 + 8 * static_cast<long>(j);
        }

        out_ << "\n# fun " << f.nome << "(";
        for (size_t j = 0; j < f.params.size(); j++) out_ << (j > 0 ? ", " : "") << f.params[j].nome;
        out_ << ")\n";
        out_ << "fun_" << f.nome << ":\n";
        out_ << "    push %rbp\n";
        if (locais > 0) out_ << "    sub $" << 8 * locais << ", %rsp\n";
        out_ << "    mov %rsp, %rbp\n";

        // Um local so fica visivel depois do proprio inicializador, entao um
        // inicializador ve os parametros, os locais anteriores e as globais
        // (inclusive uma global com o mesmo nome de um local posterior).
        long slot = 0;
        for (const Decl& d : f.locais) {
            if (d.array()) {
                out_ << "    # " << d.to_string() << " (zerado)\n";
                out_ << "    lea " << 8 * slot << "(%rbp), %rdi\n";
                out_ << "    mov $" << d.tam << ", %rcx\n";
                out_ << "    xor %rax, %rax\n";
                out_ << "    rep stosq\n";
                locais_arr_[d.nome] = {8 * slot, d.tam};
                slot += d.tam;
                continue;
            }
            out_ << "    # " << d.to_string() << "\n";
            exp(*d.exp);
            out_ << "    mov %rax, " << 8 * slot << "(%rbp)\n";
            offsets_[d.nome] = 8 * slot;
            slot++;
        }
        bloco(f.comandos);
        out_ << "    # return " << f.retorno->to_string() << ";\n";
        exp(*f.retorno);

        if (locais > 0) out_ << "    add $" << 8 * locais << ", %rsp\n";
        out_ << "    pop %rbp\n";
        out_ << "    ret\n";
        offsets_.clear();
        locais_arr_.clear();
    }
};

} // namespace

void generate_program(const Programa& programa, std::ostream& out) {
    Gerador(out).programa(programa);
}

bool generate_assembly_file(const std::string& input_file_path, const Programa& programa,
                             std::string& output_path) {
    // Mesma convencao das atividades anteriores: todo .s vai para "asm/", com o
    // nome do arquivo de entrada e a extensao trocada para .s.
    static const std::string output_dir = "asm";
    std::filesystem::create_directories(output_dir);

    std::string base_name = std::filesystem::path(input_file_path).filename().string();
    size_t last_dot = base_name.find_last_of('.');
    if (last_dot != std::string::npos) {
        base_name = base_name.substr(0, last_dot);
    }
    output_path = output_dir + "/" + base_name + ".s";

    std::ofstream out(output_path);
    if (!out.is_open()) {
        std::cerr << "Error: Could not create output file " << output_path << std::endl;
        return false;
    }
    generate_program(programa, out);
    return true;
}
