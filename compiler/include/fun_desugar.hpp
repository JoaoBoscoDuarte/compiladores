#ifndef FUN_DESUGAR_HPP
#define FUN_DESUGAR_HPP

#include "fun_ast.hpp"

// Remocao de acucar sintatico ("desugaring"). Roda depois da analise semantica
// e antes do interpretador / gerador de codigo, reescrevendo a arvore no lugar
// para sobrarem so nos do nucleo (o gerador nao sabe de nenhuma
// extensao):
//
//   v op= E            ->  v = v op (E)               (op e + - * /)
//   v++   /   v--      ->  v = v + 1   /   v = v - 1
//   A <= B             ->  (A > B) == 0
//   A >= B             ->  (A < B) == 0
//   -A                 ->  0 - A
//   !A                 ->  A == 0
//   A && B             ->  ((A == 0) + (B == 0)) == 0
//   A || B             ->  ((A == 0) + (B == 0)) < 2
//   if E { C }         ->  if E { C } else { }        (feito pelo parser: else vazio)
//   var x;             ->  var x = 0;
//   for (I; E; P) { C }  ->  I; while E { C P }
//
// Cada operando e avaliado exatamente uma vez (ver README: por isso as formas de
// <=, >=, && e || sao diferentes das sugeridas no enunciado, que repetem os
// operandos e so valem para valores 0/1).
void desugar(Programa& programa);

#endif
