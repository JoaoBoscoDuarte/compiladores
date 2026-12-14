#include "fun_semantic.hpp"
#include <unordered_map>

namespace {

// Entrada da tabela de simbolos global: uma variavel, ou uma funcao com seu
// numero de parametros formais.
struct Simbolo {
    bool funcao;
    size_t aridade;
    long long tam = -1; // tamanho do array (>= 0), ou -1 para variavel simples
};
using Globais = std::unordered_map<std::string, Simbolo>;
// Parametros e variaveis locais de uma funcao: nome -> tamanho do array, ou -1
// para variavel simples.
using Locais = std::unordered_map<std::string, long long>;

// Maior array permitido (um local fica na pilha, 8 bytes por elemento).
constexpr long long kTamanhoMaximo = 100000;

// Lancada internamente para voltar ate check_program() no primeiro erro;
// fica restrita a este arquivo.
struct CheckFailure {
    SemanticError error;
};

// Onde os nomes sao procurados: primeiro na tabela local (nula dentro do main
// e nos inicializadores globais), depois na global.
struct Escopo {
    const Globais& globais;
    const Locais* locais;
};

[[noreturn]] void fail(size_t posicao, const std::string& mensagem) {
    throw CheckFailure{{posicao, mensagem}};
}

// Tamanho do array `nome` (um local esconde um global); falha se `nome` nao foi
// declarado, e funcao ou e variavel simples.
long long tamanho_array(const std::string& nome, size_t posicao, const Escopo& escopo) {
    if (escopo.locais != nullptr) {
        auto l = escopo.locais->find(nome);
        if (l != escopo.locais->end()) {
            if (l->second < 0) fail(posicao, "'" + nome + "' nao e um array");
            return l->second;
        }
    }
    auto it = escopo.globais.find(nome);
    if (it == escopo.globais.end()) {
        fail(posicao, "array '" + nome + "' nao foi declarado");
    }
    if (it->second.funcao) fail(posicao, "'" + nome + "' e uma funcao, nao um array");
    if (it->second.tam < 0) fail(posicao, "'" + nome + "' nao e um array");
    return it->second.tam;
}

// Indice escrito como constante ('3' ou '-3') e checado na compilacao.
void check_indice_constante(const Exp& idx, long long tam, const std::string& nome, size_t posicao) {
    long long v;
    if (const Const* c = dynamic_cast<const Const*>(&idx)) {
        v = c->valor;
    } else if (const Unario* u = dynamic_cast<const Unario*>(&idx);
               u != nullptr && u->op == '-' && dynamic_cast<const Const*>(u->exp.get()) != nullptr) {
        v = -static_cast<const Const*>(u->exp.get())->valor;
    } else {
        return;
    }
    if (v < 0 || v >= tam) {
        fail(posicao, "indice " + std::to_string(v) + " fora dos limites do array '" + nome +
                          "' (tamanho " + std::to_string(tam) + ")");
    }
}

void check_exp(const Exp& exp, const Escopo& escopo) {
    if (const VarRef* ref = dynamic_cast<const VarRef*>(&exp)) {
        if (escopo.locais != nullptr) {
            auto l = escopo.locais->find(ref->nome);
            if (l != escopo.locais->end()) {
                if (l->second >= 0) fail(ref->posicao, "array '" + ref->nome + "' precisa de indice: " + ref->nome + "[i]");
                return;
            }
        }
        auto it = escopo.globais.find(ref->nome);
        if (it == escopo.globais.end()) {
            fail(ref->posicao, "variavel '" + ref->nome + "' nao foi declarada");
        }
        if (it->second.funcao) {
            fail(ref->posicao, "'" + ref->nome + "' e uma funcao, nao uma variavel");
        }
        if (it->second.tam >= 0) fail(ref->posicao, "array '" + ref->nome + "' precisa de indice: " + ref->nome + "[i]");
        return;
    }
    if (const Indice* ix = dynamic_cast<const Indice*>(&exp)) {
        long long tam = tamanho_array(ix->nome, ix->posicao, escopo);
        check_exp(*ix->idx, escopo);
        check_indice_constante(*ix->idx, tam, ix->nome, ix->posicao);
        return;
    }
    if (const OpBin* bin = dynamic_cast<const OpBin*>(&exp)) {
        check_exp(*bin->esq, escopo);
        check_exp(*bin->dir, escopo);
        return;
    }
    if (const Call* call = dynamic_cast<const Call*>(&exp)) {
        auto it = escopo.globais.find(call->nome);
        bool local = escopo.locais != nullptr && escopo.locais->count(call->nome) > 0;
        if (local || (it != escopo.globais.end() && !it->second.funcao)) {
            fail(call->posicao, "'" + call->nome + "' e uma variavel, nao uma funcao");
        }
        if (it == escopo.globais.end()) {
            fail(call->posicao, "funcao '" + call->nome + "' nao foi declarada");
        }
        if (call->args.size() != it->second.aridade) {
            fail(call->posicao, "funcao '" + call->nome + "' espera " +
                                    std::to_string(it->second.aridade) + " argumento(s), recebeu " +
                                    std::to_string(call->args.size()));
        }
        for (const auto& arg : call->args) check_exp(*arg, escopo);
        return;
    }
    if (const Unario* un = dynamic_cast<const Unario*>(&exp)) {
        check_exp(*un->exp, escopo);
        return;
    }
    // Const: nada a conferir.
}

void check_bloco(const Bloco& bloco, const Escopo& escopo);

// Atribuicao nunca cria variavel: o alvo tem que ser uma variavel local ou
// global (nunca uma funcao). Usada por todas as formas de atribuicao
// ('=', 'op=', '++', '--').
void check_alvo(const std::string& nome, size_t posicao, const Escopo& escopo) {
    if (escopo.locais != nullptr) {
        auto l = escopo.locais->find(nome);
        if (l != escopo.locais->end()) {
            if (l->second >= 0) fail(posicao, "array '" + nome + "' nao pode receber atribuicao: use " + nome + "[i] = ...");
            return;
        }
    }
    auto it = escopo.globais.find(nome);
    if (it == escopo.globais.end()) {
        fail(posicao, "atribuicao a variavel '" + nome + "' que nao foi declarada");
    }
    if (it->second.funcao) {
        fail(posicao, "'" + nome + "' e uma funcao: nao pode receber atribuicao");
    }
    if (it->second.tam >= 0) fail(posicao, "array '" + nome + "' nao pode receber atribuicao: use " + nome + "[i] = ...");
}

void check_cmd(const Cmd& cmd, const Escopo& escopo) {
    if (const Atrib* atrib = dynamic_cast<const Atrib*>(&cmd)) {
        check_alvo(atrib->nome, atrib->posicao, escopo);
        check_exp(*atrib->exp, escopo);
        return;
    }
    if (const AtribIdx* ai = dynamic_cast<const AtribIdx*>(&cmd)) {
        long long tam = tamanho_array(ai->nome, ai->posicao, escopo);
        check_exp(*ai->idx, escopo);
        check_indice_constante(*ai->idx, tam, ai->nome, ai->posicao);
        check_exp(*ai->exp, escopo);
        return;
    }
    if (const CompoundAssign* comp = dynamic_cast<const CompoundAssign*>(&cmd)) {
        check_alvo(comp->nome, comp->posicao, escopo);
        check_exp(*comp->exp, escopo);
        return;
    }
    if (const IncDec* inc = dynamic_cast<const IncDec*>(&cmd)) {
        check_alvo(inc->nome, inc->posicao, escopo);
        return;
    }
    if (const For* loop = dynamic_cast<const For*>(&cmd)) {
        check_cmd(*loop->init, escopo);
        check_exp(*loop->cond, escopo);
        check_cmd(*loop->passo, escopo);
        check_bloco(loop->corpo, escopo);
        return;
    }
    if (const If* cond = dynamic_cast<const If*>(&cmd)) {
        check_exp(*cond->cond, escopo);
        check_bloco(cond->entao, escopo);
        check_bloco(cond->senao, escopo);
        return;
    }
    if (const While* loop = dynamic_cast<const While*>(&cmd)) {
        check_exp(*loop->cond, escopo);
        check_bloco(loop->corpo, escopo);
    }
}

void check_bloco(const Bloco& bloco, const Escopo& escopo) {
    for (const auto& cmd : bloco) {
        check_cmd(*cmd, escopo);
    }
}

void check_tamanho(const Decl& d) {
    if (d.array() && (d.tam < 1 || d.tam > kTamanhoMaximo)) {
        fail(d.posicao, "tamanho do array '" + d.nome + "' deve estar entre 1 e " + std::to_string(kTamanhoMaximo));
    }
}

void check_funcao(const FunDecl& fun, const Globais& globais) {
    Locais locais;
    Escopo escopo{globais, &locais};
    for (const Param& p : fun.params) {
        if (!locais.emplace(p.nome, -1).second) {
            fail(p.posicao, "parametro '" + p.nome + "' repetido na funcao '" + fun.nome + "'");
        }
    }
    // Um inicializador local so ve os parametros e os locais declarados
    // antes dele.
    for (const Decl& d : fun.locais) {
        if (d.exp) check_exp(*d.exp, escopo); // nulo: "var x;" (acucar para "= 0") ou um array
        check_tamanho(d);
        if (!locais.emplace(d.nome, d.tam).second) {
            fail(d.posicao, "variavel '" + d.nome + "' ja foi declarada na funcao '" + fun.nome + "'");
        }
    }
    check_bloco(fun.comandos, escopo);
    check_exp(*fun.retorno, escopo);
}

} // namespace

bool check_program(const Programa& programa, SemanticError& error) {
    try {
        Globais globais;
        Escopo global{globais, nullptr};
        for (const Declaracao& d : programa.declaracoes) {
            if (d.fun) {
                const FunDecl& fun = *d.fun;
                if (globais.count(fun.nome) > 0) {
                    fail(fun.posicao, "'" + fun.nome + "' ja foi declarado");
                }
                // Entra antes do corpo para a funcao poder chamar a si mesma.
                globais[fun.nome] = {true, fun.params.size(), -1};
                check_funcao(fun, globais);
            } else {
                if (d.var.exp) check_exp(*d.var.exp, global); // nulo: "var x;" ou um array
                check_tamanho(d.var);
                if (globais.count(d.var.nome) > 0) {
                    fail(d.var.posicao, "'" + d.var.nome + "' ja foi declarado");
                }
                globais[d.var.nome] = {false, 0, d.var.tam};
            }
        }
        check_bloco(programa.comandos, global);
        check_exp(*programa.exp_final, global);
        return true;
    } catch (const CheckFailure& failure) {
        error = failure.error;
        return false;
    }
}
