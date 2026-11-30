#ifndef FUN_DESUGAR_HPP
#define FUN_DESUGAR_HPP

#include "fun_ast.hpp"

// Syntactic-sugar removal ("desugaring"). Runs after the semantic analysis
// and before the interpreter / code generator, rewriting the tree in place
// so that only core nodes are left (the generator is not aware of any
// extension):
//
//   v op= E            ->  v = v op (E)               (op is + - * /)
//   v++   /   v--      ->  v = v + 1   /   v = v - 1
//   A <= B             ->  (A > B) == 0
//   A >= B             ->  (A < B) == 0
//   -A                 ->  0 - A
//   !A                 ->  A == 0
//   A && B             ->  ((A == 0) + (B == 0)) == 0
//   A || B             ->  ((A == 0) + (B == 0)) < 2
//   if E { C }         ->  if E { C } else { }        (done by the parser: empty else)
//   var x;             ->  var x = 0;
//   for (I; E; P) { C }  ->  I; while E { C P }
//
// Every operand is evaluated exactly once (see README: this is why the
// forms for <=, >=, && and || differ from the ones suggested in the guide,
// which repeat the operands and only hold for 0/1 values).
void desugar(Programa& programa);

#endif
