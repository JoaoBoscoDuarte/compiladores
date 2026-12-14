#ifndef FUN_PARSER_HPP
#define FUN_PARSER_HPP

#include "fun_ast.hpp"
#include "fun_lexer.hpp"
#include <vector>

// Erro sintatico: o token encontrado nao cabe na gramatica naquele ponto.
struct SyntaxError {
    size_t posicao;
    std::string mensagem;
};

// Parser de descida recursiva para Fun (com as extensoes de acucar sintatico
// da Atividade 10, marcadas "acucar"; o parser cria nos de acucar e desugar()
// os reescreve depois):
//   <programa> ::= <decl>* 'main' '{' <cmd>* 'return' <exp> ';' '}'
//   <decl>     ::= <vardecl> | <fundecl>
//   <fundecl>  ::= 'fun' <id> '(' <arglist>? ')'
//                  '{' <vardecl>* <cmd>* 'return' <exp> ';' '}'
//   <arglist>  ::= <id> | <id> ',' <arglist>
//   <vardecl>  ::= 'var' <id> ('=' <exp>)? ';'                  (sem inicializador: acucar)
//                | 'var' <id> '[' <num> ']' ';'                (array de inteiros)
//   <cmd>      ::= <if> | <while> | <for> | <simples> ';'
//   <simples>  ::= <id> '=' <exp>
//                | <id> '[' <exp> ']' '=' <exp>                (elemento de array)
//                | <id> ('+=' | '-=' | '*=' | '/=') <exp>       (acucar)
//                | <id> '++' | <id> '--'                        (acucar)
//   <if>       ::= 'if' <exp> '{' <cmd>* '}' ('else' '{' <cmd>* '}')?   (sem else: acucar)
//   <while>    ::= 'while' <exp> '{' <cmd>* '}'
//   <for>      ::= 'for' '(' <simples> ';' <exp> ';' <simples> ')' '{' <cmd>* '}'   (acucar)
//   <exp>      ::= <and> ('||' <and>)*                           (acucar)
//   <and>      ::= <cmp> ('&&' <cmp>)*                           (acucar)
//   <cmp>      ::= <exp_a> (('<' | '>' | '==' | '<=' | '>=') <exp_a>)*   ('<=', '>=': acucar)
//   <exp_a>    ::= <exp_m> (('+' | '-') <exp_m>)*
//   <exp_m>    ::= <un> (('*' | '/') <un>)*
//   <un>       ::= ('-' | '!') <un> | <prim>                     (acucar)
//   <prim>     ::= <num> | <id> | <id> '[' <exp> ']' | '(' <exp> ')' | <fun>
//   <fun>      ::= <id> '(' <params>? ')'
//   <params>   ::= <exp> | <exp> ',' <params>
// Consome toda a lista de tokens; devolve true se deu certo (programa
// preenchido) ou false no primeiro erro sintatico (preenche error no lugar).
bool parse(const std::vector<Token>& tokens, Programa& programa, SyntaxError& error);

#endif
