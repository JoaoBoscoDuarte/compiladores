# Compilador
> x86-64 / Linux

Compilador da disciplina, construído incrementalmente a cada atividade.
`fun` (Atividades 4 a 10, estado atual: Atividade 10) — linguagem Fun (Atividade 9: funções) estendida com açúcar sintático.
As extensões são reconhecidas pelo parser e eliminadas por uma etapa de
transformação da árvore (`desugar`, em `fun_desugar.cpp`) que roda **depois
da análise semântica e antes do interpretador/gerador de código**; o gerador
de código não foi alterado.

## Extensões

| Açúcar | Transformação |
|---|---|
| `v += E` `-=` `*=` `/=` | `v = v op (E)` |
| `v++;` `v--;` (só como comando) | `v = v + 1;` `v = v - 1;` |
| `A <= B`, `A >= B` | `(A > B) == 0`, `(A < B) == 0` |
| `-A` | `0 - A` (precedência mais alta que `*` e `/`) |
| `!A` | `A == 0` |
| `A && B` | `((A == 0) + (B == 0)) == 0` |
| `A \|\| B` | `((A == 0) + (B == 0)) < 2` |
| `if E { C }` | `if E { C } else { }` |
| `var x;` | `var x = 0;` |
| `for (I; E; P) { C }` | `I; while E { C P }` |

Precedência (menor para maior): `\|\|`, `&&`, `< > <= >= ==`, `+ -`, `* /`,
unários `- !`. Em `for`, `I` e `P` são atribuições (`x = e`, `x op= e`, `x++`,
`x--`); as três partes são obrigatórias e as variáveis devem estar declaradas.

Diferenças em relação ao guia (resultado igual ao do guia quando os operandos
são 0/1 e não têm efeitos colaterais):
- `<=`, `>=`: o guia usa `(A<B)+(A==B)`, que repete `A` e `B`. Em Fun uma
  chamada pode alterar variáveis globais, então a forma acima avalia cada
  operando uma única vez.
- `&&`, `||`, `!`: as fórmulas do guia (`(A+B)==2`, `(A+B)>0`, `1-A`) só valem
  para 0/1; em Fun qualquer valor diferente de zero é verdadeiro (por exemplo
  `2 && 3`). As formas acima valem para qualquer inteiro. Sem curto-circuito:
  os dois operandos são sempre avaliados.
- `x--1` e `--x` são lidos como o token `--` (como em C); para negar duas vezes
  escreva `- -x`. Um `&` ou `|` isolado continua sendo erro léxico.
- O restante é como na Atividade 9 (rótulos `fun_`/`var_`, vírgula sobrando é
  erro, redeclaração é erro semântico, ordem de avaliação de argumentos e
  comparações da direita para a esquerda).

## Compilar o compilador

```sh
make
```

Gera `bin/fun`. `make clean` remove `bin/` e `obj/`.

## Executar

```sh
./bin/fun [--tokens] [--tree] [--eval] [--asm] <arquivo.fun>
```

- `--tokens`: sequência de tokens.
- `--tree`: globais, funções e bloco `main` **após o desaçucaramento**.
- `--eval`: executa o programa no interpretador e imprime o valor retornado.
- `--asm`: gera o assembly em `asm/<nome>.s` (padrão se nenhuma opção for dada).

Erros léxicos, sintáticos e semânticos informam a posição e encerram com
código 1. Para montar e executar o programa gerado (a partir desta pasta):

```sh
./bin/fun tests/fun_sugar_for.fun
as --64 -o asm/fun_sugar_for.o asm/fun_sugar_for.s && ld -o asm/fun_sugar_for asm/fun_sugar_for.o
./asm/fun_sugar_for    # imprime 1248055
```

## Executar os testes

```sh
make && ./tests/run_fun_tests.sh
```

Compila, monta, executa e compara o resultado do assembly com o valor
esperado e com o do interpretador (requer `as` e `ld`). Cobre os testes da
Atividade 9 (funções, recursão, escopo, erros) e, para cada extensão: valores
esperados, igualdade entre a árvore desaçucarada e o mesmo programa escrito à
mão na linguagem núcleo (`tests/fun_arvore_*`), programas inválidos (erros
léxicos, sintáticos e semânticos), programas grandes gerados e 40 pares de
programas aleatórios (com açúcar e equivalente só com a linguagem núcleo,
gerados por `tests/gen_par.awk`) que precisam dar o mesmo resultado.

## Grupo
- GUILHERME URTIGA LOPES SILVA
- JOÃO BOSCO DUARTE FILHO
- JOÃO VICTOR OLIVEIRA SANTOS

## Uso de LLM

O assistente de IA (Claude Code) implementou a extensão do compilador Fun
com açúcar sintático (novos tokens, parser, análise semântica dos novos nós,
etapa de desaçucaramento), os testes e esta documentação, a partir do
enunciado e do código da Atividade 9 (consolidado aqui como versão atual). O grupo revisou e testou o resultado.
