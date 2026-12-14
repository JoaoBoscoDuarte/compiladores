#ifndef FUN_SEMANTIC_HPP
#define FUN_SEMANTIC_HPP

#include "fun_ast.hpp"
#include <string>

// Erro semantico: nome nao declarado, nome usado como o tipo errado de coisa
// (variavel x funcao), numero errado de argumentos ou redeclaracao.
struct SemanticError {
    size_t posicao;
    std::string mensagem;
};

// Percorre as declaracoes na ordem do fonte com uma tabela de simbolos global
// (nome -> variavel, ou funcao com sua aridade). A funcao entra na tabela
// antes de o corpo ser analisado, entao recursao direta e aceita; referir uma
// funcao declarada depois (recursao mutua) e rejeitado.
// O corpo de cada funcao e conferido com uma tabela local (parametros +
// variaveis locais, que escondem globais de mesmo nome) na frente da global.
// Os nos de acucar sintatico (atribuicao composta, ++/--, for, operadores
// unarios, ...) sao conferidos como foram escritos, antes de desugar() rodar.
// Devolve true se tudo for resolvido, false no primeiro erro encontrado
// (preenche error).
bool check_program(const Programa& programa, SemanticError& error);

#endif
