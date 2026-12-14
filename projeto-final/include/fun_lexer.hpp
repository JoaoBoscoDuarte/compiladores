#ifndef FUN_LEXER_HPP
#define FUN_LEXER_HPP

#include <string>
#include <vector>

// Classes de token da linguagem Fun.
enum class TokenType {
    Numero,
    Identificador,
    ParenEsq,
    ParenDir,
    ChaveEsq,
    ChaveDir,
    Soma,
    Sub,
    Mult,
    Div,
    Menor,
    Maior,
    IgualIgual, // '==' (comparacao)
    PontoVirgula,
    Virgula,
    Igual,      // '=' (declaracao / atribuicao)
    If,
    Else,
    While,
    Return,
    Fun,
    Var,
    Main,
    For,
    // Tokens das extensoes de acucar sintatico (Atividade 10)
    MaisIgual,   // +=
    MenosIgual,  // -=
    VezesIgual,  // *=
    DivIgual,    // /=
    MaisMais,    // ++
    MenosMenos,  // --
    MenorIgual,  // <=
    MaiorIgual,  // >=
    EE,          // &&
    OuOu,        // ||
    Exclama,     // !
    // Tokens da extensao de arrays (Projeto Final)
    ColcheteEsq, // [
    ColcheteDir  // ]
};

struct Token {
    TokenType tipo;
    std::string lexema;
    size_t posicao; // posicao do primeiro caractere no fonte
};

std::string token_type_name(TokenType tipo);

// Erro lexico: caractere nao reconhecido em certa posicao
// (tambem usado para numero seguido direto de letra, ex.: "237axy").
struct LexError {
    size_t posicao;
    char caractere;
};

// Percorre todo o fonte e produz a sequencia de tokens.
// Devolve true se deu certo (tokens preenchido); false no primeiro erro
// lexico encontrado (preenche error no lugar).
bool tokenize(const std::string& source, std::vector<Token>& tokens, LexError& error);

#endif
