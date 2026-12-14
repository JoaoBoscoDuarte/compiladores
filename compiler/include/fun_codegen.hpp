#ifndef FUN_CODEGEN_HPP
#define FUN_CODEGEN_HPP

#include "fun_ast.hpp"
#include <ostream>
#include <string>

// Emite o programa completo: secao .bss com um .lcomm por variavel global,
// depois .text com _start (inicializadores globais, o bloco main e sua
// expressao de retorno), seguido do codigo de cada funcao e do runtime.
// Ver em fun_codegen.cpp o esquema de traducao e a convencao de
// chamada.
void generate_program(const Programa& programa, std::ostream& out);

// Grava o assembly do programa em asm/<nome-do-arquivo>.s, criando o
// diretorio se preciso. Devolve false (e avisa em stderr) em erro de E/S.
bool generate_assembly_file(const std::string& input_file_path, const Programa& programa,
                             std::string& output_path);

#endif
