#ifndef FUN_PARSER_HPP
#define FUN_PARSER_HPP

#include "fun_ast.hpp"
#include "fun_lexer.hpp"
#include <vector>

// Syntax error: token found doesn't fit the grammar at that point.
struct SyntaxError {
    size_t posicao;
    std::string mensagem;
};

// Recursive-descent parser for Fun (with the syntactic-sugar extensions of
// Activity 10, marked "sugar"; the parser builds sugar nodes and desugar()
// rewrites them later):
//   <programa> ::= <decl>* 'main' '{' <cmd>* 'return' <exp> ';' '}'
//   <decl>     ::= <vardecl> | <fundecl>
//   <fundecl>  ::= 'fun' <id> '(' <arglist>? ')'
//                  '{' <vardecl>* <cmd>* 'return' <exp> ';' '}'
//   <arglist>  ::= <id> | <id> ',' <arglist>
//   <vardecl>  ::= 'var' <id> ('=' <exp>)? ';'                  (no initializer: sugar)
//                | 'var' <id> '[' <num> ']' ';'                (array of integers)
//   <cmd>      ::= <if> | <while> | <for> | <simples> ';'
//   <simples>  ::= <id> '=' <exp>
//                | <id> '[' <exp> ']' '=' <exp>                (array element)
//                | <id> ('+=' | '-=' | '*=' | '/=') <exp>       (sugar)
//                | <id> '++' | <id> '--'                        (sugar)
//   <if>       ::= 'if' <exp> '{' <cmd>* '}' ('else' '{' <cmd>* '}')?   (no else: sugar)
//   <while>    ::= 'while' <exp> '{' <cmd>* '}'
//   <for>      ::= 'for' '(' <simples> ';' <exp> ';' <simples> ')' '{' <cmd>* '}'   (sugar)
//   <exp>      ::= <and> ('||' <and>)*                           (sugar)
//   <and>      ::= <cmp> ('&&' <cmp>)*                           (sugar)
//   <cmp>      ::= <exp_a> (('<' | '>' | '==' | '<=' | '>=') <exp_a>)*   ('<=', '>=': sugar)
//   <exp_a>    ::= <exp_m> (('+' | '-') <exp_m>)*
//   <exp_m>    ::= <un> (('*' | '/') <un>)*
//   <un>       ::= ('-' | '!') <un> | <prim>                     (sugar)
//   <prim>     ::= <num> | <id> | <id> '[' <exp> ']' | '(' <exp> ')' | <fun>
//   <fun>      ::= <id> '(' <params>? ')'
//   <params>   ::= <exp> | <exp> ',' <params>
// Consumes the whole token stream; returns true on success (programa filled
// in) or false on the first syntax error (error filled in instead).
bool parse(const std::vector<Token>& tokens, Programa& programa, SyntaxError& error);

#endif
