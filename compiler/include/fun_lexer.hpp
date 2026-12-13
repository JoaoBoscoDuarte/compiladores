#ifndef FUN_LEXER_HPP
#define FUN_LEXER_HPP

#include <string>
#include <vector>

// Token classes for the Fun language.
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
    IgualIgual, // '==' (comparison)
    PontoVirgula,
    Virgula,
    Igual,      // '=' (declaration / assignment)
    If,
    Else,
    While,
    Return,
    Fun,
    Var,
    Main,
    For,
    // Tokens of the syntactic-sugar extensions (Activity 10)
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
    // Tokens of the arrays extension (Projeto Final)
    ColcheteEsq, // [
    ColcheteDir  // ]
};

struct Token {
    TokenType tipo;
    std::string lexema;
    size_t posicao; // offset of the first character in the source
};

std::string token_type_name(TokenType tipo);

// Lexical error: an unrecognized character was found at a given position
// (also used for a number immediately followed by a letter, e.g. "237axy").
struct LexError {
    size_t posicao;
    char caractere;
};

// Scans the whole source and produces the token sequence.
// Returns true on success (tokens filled in); false on the first lexical
// error found (error filled in instead).
bool tokenize(const std::string& source, std::vector<Token>& tokens, LexError& error);

#endif
