# Projeto Final - Compilador Fun com arrays de inteiros

Compilador da linguagem Fun para x86-64/Linux, em C++17.

## Grupo
- GUILHERME URTIGA LOPES SILVA
- JOÃO BOSCO DUARTE FILHO
- JOÃO VICTOR OLIVEIRA SANTOS

## Compilar o compilador

Requer `g++`, `make`, `as` e `ld`.

```sh
make
```

Gera `bin/fun`.

## Gerar o executável

Os comandos devem ser rodados a partir desta pasta (o assembly inclui
`x86-64-linux/runtime.s` por caminho relativo).

```sh
./bin/fun tests/fun_arr_crivo.fun
as --64 -o asm/fun_arr_crivo.o asm/fun_arr_crivo.s
ld -o asm/fun_arr_crivo asm/fun_arr_crivo.o
./asm/fun_arr_crivo    # imprime 168
```

Opções de `bin/fun`: `--asm` (padrão, gera `asm/<nome>.s`), `--eval`
(interpreta e imprime o resultado), `--tokens` e `--tree` (árvore após o
desaçucaramento).

## Executar os testes

```sh
make && bash tests/run_fun_tests.sh
```

## Extensão do projeto final: arrays de inteiros

```
var a[10];              // global ou local; tamanho de 1 a 100000; começa em 0
a[i] = a[i - 1] + 2;    // escrita de um elemento
return a[3] * 2;        // leitura (o índice é qualquer expressão)
```

- Índice fora dos limites: erro de compilação se for constante; senão erro em
  execução, com mensagem em stderr e código de saída 2.
- Arrays só são usados com índice: não podem ser atribuídos inteiros, passados
  como argumento nem ter inicializador; `a[i] += e` e `a[i]++` não existem.
- O índice é calculado antes do valor atribuído.
- A pilha é a do sistema (8 MB): recursão muito profunda ou muitos arrays locais
  grandes terminam em *segmentation fault*.

## Extensões anteriores: açúcar sintático (Atividade 10)

| Açúcar | Transformação |
|---|---|
| `v += e` (`-=` `*=` `/=`) | `v = v + (e)` |
| `v++;` `v--;` (só como comando) | `v = v + 1;` `v = v - 1;` |
| `a <= b`, `a >= b` | `(a > b) == 0`, `(a < b) == 0` |
| `-a` | `0 - a` |
| `!a` | `a == 0` |
| `a && b` | `((a == 0) + (b == 0)) == 0` |
| `a \|\| b` | `((a == 0) + (b == 0)) < 2` |
| `if e { c }` | `if e { c } else { }` |
| `var x;` | `var x = 0;` |
| `for (i; e; p) { c }` | `i; while e { c p }` |

`&&` e `||` não têm curto-circuito. As formas acima avaliam cada operando uma
única vez e valem para qualquer inteiro.

## Uso de LLM

O assistente de IA Claude Code implementou as extensões (açúcar sintático e
arrays), os testes, os comentários do código e esta documentação, a partir dos
enunciados. O grupo revisou e testou o resultado.
