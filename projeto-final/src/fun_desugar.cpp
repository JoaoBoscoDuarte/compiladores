#include "fun_desugar.hpp"

namespace {

std::unique_ptr<Exp> konst(long long v) { return std::make_unique<Const>(v); }

std::unique_ptr<Exp> bin(char op, std::unique_ptr<Exp> esq, std::unique_ptr<Exp> dir) {
    return std::make_unique<OpBin>(op, std::move(esq), std::move(dir));
}

// x == 0 (1 quando x e zero, 0 caso contrario): a negacao logica de qualquer valor.
std::unique_ptr<Exp> eh_zero(std::unique_ptr<Exp> x) { return bin('=', std::move(x), konst(0)); }

std::unique_ptr<Exp> exp(std::unique_ptr<Exp> e) {
    if (Call* call = dynamic_cast<Call*>(e.get())) {
        for (auto& arg : call->args) arg = exp(std::move(arg));
        return e;
    }
    if (Indice* ix = dynamic_cast<Indice*>(e.get())) {
        ix->idx = exp(std::move(ix->idx));
        return e;
    }
    if (Unario* un = dynamic_cast<Unario*>(e.get())) {
        std::unique_ptr<Exp> a = exp(std::move(un->exp));
        if (un->op == '-') return bin('-', konst(0), std::move(a)); // -A  ->  0 - A
        return eh_zero(std::move(a));                               // !A  ->  A == 0
    }
    if (OpBin* b = dynamic_cast<OpBin*>(e.get())) {
        std::unique_ptr<Exp> esq = exp(std::move(b->esq));
        std::unique_ptr<Exp> dir = exp(std::move(b->dir));
        switch (b->op) {
            case 'l': // A <= B  ->  (A > B) == 0
                return eh_zero(bin('>', std::move(esq), std::move(dir)));
            case 'g': // A >= B  ->  (A < B) == 0
                return eh_zero(bin('<', std::move(esq), std::move(dir)));
            case '&': // A && B  ->  ((A == 0) + (B == 0)) == 0
                return eh_zero(bin('+', eh_zero(std::move(esq)), eh_zero(std::move(dir))));
            case '|': // A || B  ->  ((A == 0) + (B == 0)) < 2
                return bin('<', bin('+', eh_zero(std::move(esq)), eh_zero(std::move(dir))), konst(2));
            default:  // operador do nucleo: mantem o no, filhos ja reescritos
                b->esq = std::move(esq);
                b->dir = std::move(dir);
                return e;
        }
    }
    return e; // Const, VarRef
}

void bloco(Bloco& b);

// Reescreve um comando, acrescentando o resultado (talvez varios comandos,
// como no 'for') em `out`.
void cmd(std::unique_ptr<Cmd> c, Bloco& out) {
    if (Atrib* a = dynamic_cast<Atrib*>(c.get())) {
        a->exp = exp(std::move(a->exp));
        out.push_back(std::move(c));
        
    } else if (AtribIdx* ai = dynamic_cast<AtribIdx*>(c.get())) {
        ai->idx = exp(std::move(ai->idx));
        ai->exp = exp(std::move(ai->exp));
        out.push_back(std::move(c));
    } else if (CompoundAssign* comp = dynamic_cast<CompoundAssign*>(c.get())) {
        // v op= E  ->  v = v op (E): o operador se aplica a arvore inteira de E,
        // entao a precedencia dos operadores de E e mantida.
        out.push_back(std::make_unique<Atrib>(
            comp->nome, comp->posicao,
            bin(comp->op, std::make_unique<VarRef>(comp->nome, comp->posicao), exp(std::move(comp->exp)))));
    } else if (IncDec* inc = dynamic_cast<IncDec*>(c.get())) {
        out.push_back(std::make_unique<Atrib>(
            inc->nome, inc->posicao,
            bin(inc->op, std::make_unique<VarRef>(inc->nome, inc->posicao), konst(1))));
    } else if (If* cond = dynamic_cast<If*>(c.get())) {
        cond->cond = exp(std::move(cond->cond));
        bloco(cond->entao);
        bloco(cond->senao);
        out.push_back(std::move(c));
    } else if (While* loop = dynamic_cast<While*>(c.get())) {
        loop->cond = exp(std::move(loop->cond));
        bloco(loop->corpo);
        out.push_back(std::move(c));
    } else if (For* f = dynamic_cast<For*>(c.get())) {
        // for (I; E; P) { C }  ->  I; while E { C P }
        cmd(std::move(f->init), out);
        Bloco corpo = std::move(f->corpo);
        bloco(corpo);
        cmd(std::move(f->passo), corpo);
        out.push_back(std::make_unique<While>(exp(std::move(f->cond)), std::move(corpo)));
    }
}

void bloco(Bloco& b) {
    Bloco novo;
    for (auto& c : b) cmd(std::move(c), novo);
    b = std::move(novo);
}

void decl(Decl& d) {
    // var x;  ->  var x = 0;
    if (d.array()) return; // "var a[n];": sem inicializador (tudo zero)
    d.exp = d.exp ? exp(std::move(d.exp)) : konst(0);
}

} // namespace

void desugar(Programa& programa) {
    for (Declaracao& d : programa.declaracoes) {
        if (d.fun) {
            for (Decl& l : d.fun->locais) decl(l);
            bloco(d.fun->comandos);
            d.fun->retorno = exp(std::move(d.fun->retorno));
        } else {
            decl(d.var);
        }
    }
    bloco(programa.comandos);
    programa.exp_final = exp(std::move(programa.exp_final));
}
