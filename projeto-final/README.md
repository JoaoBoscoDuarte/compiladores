# Projeto Final - Fun com arrays de inteiros

Compilador da linguagem Fun (Atividade 10, com açúcar sintático) estendido
com **arrays de inteiros** (extensão de complexidade média). Passa por todas
as etapas: léxico, sintaxe, semântica, interpretador (`--eval`) e geração de
código x86-64 (`--asm`).

## Arrays

```
var a[10];              // global ou local a uma função; tamanho fixo (1 a 100000), tudo 0
a[i] = a[i - 1] + 2;    // atribuição a um elemento (comando)
return a[3] * 2;        // leitura de um elemento (expressão; o índice pode ser qualquer expressão)
```

- Acesso fora dos limites (`i < 0` ou `i >= tamanho`) é verificado **em tempo
  de execução**: o programa imprime `Erro de execucao: ...` em stderr e termina
  com código 2 (assembly e interpretador). Um índice constante fora dos limites
  (`a[5]` num array de 5, `a[-1]`) é erro semântico, na compilação.
- Array global: `.lcomm var_a, 8*N`. Array local: N posições seguidas do quadro
  da função, zeradas na entrada (`rep stosq`). O elemento `a[i]` é lido/escrito
  em `base(,%rax,8)`, com o índice já verificado.
- A pilha do programa compilado é a do sistema (8 MB por padrão): recursão muito
  profunda ou muitos arrays locais grandes terminam em *segmentation fault*
  (`ulimit -s unlimited` contorna).
- O índice é calculado antes do valor (`a[f()] = g()` chama `f` primeiro).
- Um array local esconde uma variável global de mesmo nome. Arrays têm que ser
  usados sempre com índice: não podem ser atribuídos, passados como argumento,
  nem usados com `++` ou `+=`; `a[i] += e`, `a[i]++` e inicializador
  (`var a[3] = 1;`) não existem (use `a[i] = a[i] + e;`).

Mudanças no compilador: tokens `[` `]`; nós `Indice` e `AtribIdx` na árvore;
`var a[N];` no parser; tamanhos e usos conferidos na análise semântica;
geração de código e interpretador para os acessos; `erro_limite` no
`runtime.s`. As extensões da Atividade 10 continuam valendo (inclusive dentro
de índices e dos operandos).

## Compilar o compilador

```sh
make
```

Gera `bin/fun`. `make clean` remove `bin/` e `obj/`.

## Executar

```sh
./bin/fun [--tokens] [--tree] [--eval] [--asm] <arquivo.fun>
```

`--eval` executa no interpretador e imprime o valor retornado; `--asm` (padrão)
gera `asm/<nome>.s`. Para montar e executar (a partir desta pasta):

```sh
./bin/fun tests/fun_arr_crivo.fun
as --64 -o asm/fun_arr_crivo.o asm/fun_arr_crivo.s && ld -o asm/fun_arr_crivo asm/fun_arr_crivo.o
./asm/fun_arr_crivo    # imprime 168
```

## Executar os testes

```sh
make && ./tests/run_fun_tests.sh
```

Compila, monta, executa e compara o assembly com o valor esperado e com o
interpretador (requer `as` e `ld`). Cobre as atividades anteriores e, para
arrays: valores esperados (crivo, bubble sort, Fibonacci com tabela, matrizes,
recursão com array local, ordem de avaliação, arrays de 100000 elementos),
erros de limites em tempo de execução, erros léxicos/sintáticos/semânticos e
40 programas aleatórios (`tests/gen_arr.awk`) em que assembly e interpretador
têm que concordar.

## Grupo
- GUILHERME URTIGA LOPES SILVA
- JOÃO BOSCO DUARTE FILHO
- JOÃO VICTOR OLIVEIRA SANTOS

## Uso de LLM

O assistente de IA (Claude Code) implementou a extensão de arrays (parser,
análise semântica, interpretador, geração de código), os testes e esta
documentação, a partir do enunciado e do código da Atividade 10. O grupo
revisou e testou o resultado.
