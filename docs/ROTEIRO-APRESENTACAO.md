# Roteiro de apresentação — Projeto Final de Compiladores

Compilador da linguagem **Fun** (funções, açúcar sintático e **arrays de inteiros**) em C++17, gerando assembly x86-64 para Linux.

Este documento é material de estudo e de apoio à apresentação. Não faz parte da entrega (a entrega é a pasta `projeto-final/`). Foi escrito para ser lido de ponta a ponta uma vez e depois consultado por seção durante o ensaio.

**Sumário**

1. Sobre o projeto
2. O que foi feito, atividade por atividade
3. Organização e estrutura do repositório
4. Visão geral: o compilador e como as partes se conectam
5. A linguagem Fun (gramática e regras)
6. Cada parte do compilador, explicada
   - 6.1 Driver (`fun.cpp`)
   - 6.2 Análise léxica (`fun_lexer`)
   - 6.3 Árvore sintática e interpretador (`fun_ast.hpp`)
   - 6.4 Análise sintática (`fun_parser`)
   - 6.5 Análise semântica (`fun_semantic`)
   - 6.6 Desaçucaramento (`fun_desugar`)
   - 6.7 Geração de código (`fun_codegen`)
   - 6.8 Runtime em assembly (`runtime.s`)
   - 6.9 Makefile
7. Interpretador e assembly: por que dão o mesmo resultado
8. O Projeto Final: arrays de inteiros
9. Os testes: como funciona cada um
10. Como escrever programas em Fun (para decorar e mostrar)
11. Como compilar, executar e depurar; roteiro da demonstração ao vivo
12. Perguntas que o professor pode fazer, com respostas
13. Cola de números e fatos

---

## Como usar este roteiro

**Sugestão de divisão entre os três integrantes** (cerca de 15 a 20 minutos no total; ajuste ao tempo que o professor der):

| Parte | Conteúdo | Seções | Tempo |
|---|---|---|---|
| 1 | Contexto, linguagem, pipeline, estrutura do repositório, o que foi feito | 1 a 5 | 4 min |
| 2 | Cada etapa do compilador (léxico, sintaxe, semântica, desaçucaramento, código, runtime) | 6 | 6 min |
| 3 | Projeto final (arrays), testes e demonstração ao vivo | 8 a 11 | 6 min |

Cada integrante precisa saber responder as perguntas da seção 12 inteira: o professor pode perguntar qualquer parte a qualquer um.

**Regra de ouro da demonstração:** sempre mostrar a mesma coisa em três formas, na ordem do compilador — o código-fonte, `--tree` (a árvore depois do desaçucaramento) e o `.s` gerado — e terminar executando o binário. É a forma mais clara de mostrar que cada etapa faz uma coisa só.

---

# 1. Sobre o projeto

## 1.1 O que é

É um **compilador** escrito em C++17 para uma linguagem imperativa pequena chamada **Fun**. Ele lê um arquivo `.fun`, verifica se o programa é válido e produz um arquivo em assembly x86-64 (sintaxe AT&T, para o montador `as` do GNU). O assembly é montado com `as`, ligado com `ld` e executado direto no Linux, sem biblioteca C: o programa começa em `_start`, imprime o valor retornado por `main` usando a chamada de sistema `write` e termina com `exit`.

O compilador também tem um **interpretador** embutido (`--eval`), que executa a árvore sintática diretamente. Ele existe por dois motivos: depurar a linguagem sem passar pelo assembly e servir de **oráculo** nos testes (o resultado do programa compilado tem que ser igual ao do interpretador).

## 1.2 Disciplina e forma de trabalho

O projeto é da disciplina de Construção de Compiladores (professor Andrei Formiga), feito por três alunos:

- GUILHERME URTIGA LOPES SILVA
- JOÃO BOSCO DUARTE FILHO
- JOÃO VICTOR OLIVEIRA SANTOS

O compilador foi construído de forma **incremental**: a cada atividade a linguagem ganhou uma capacidade nova e o compilador do passo anterior foi estendido, nunca reescrito do zero. O Projeto Final é o último passo dessa sequência.

## 1.3 A cadeia de linguagens (como a linguagem foi crescendo)

| Atividade | Linguagem | O que acrescentou |
|---|---|---|
| 2, 3 | CI / expressões em assembly | Primeiros compiladores e esquema de geração de código |
| 4 | EC1 | Léxico, sintaxe e interpretador de expressões constantes, totalmente parentesadas, como `(2 + (3 * 4))` |
| 5 | EC1 completo | Geração de código x86-64 com esquema de pilha |
| 6 | EC2 | Precedência e associatividade sem parênteses obrigatórios (`2 + 3 * 4`) |
| 7 | EV | Variáveis, análise semântica e tabela de símbolos |
| 8 | Cmd | Comandos: atribuição, `if`/`else`, `while`; comparações `<`, `>`, `==` |
| 9 | **Fun** | Funções com parâmetros, variáveis locais e recursão; variáveis globais |
| 10 | Fun + açúcar | Extensões implementadas só por transformação da árvore (`+=`, `++`, `<=`, `-A`, `&&`, `for`...) |
| Final | Fun + arrays | **Arrays de inteiros** com verificação de limites em tempo de execução |

Ideia importante para a apresentação: o **gerador de código só aprendeu coisas novas quando a linguagem exigiu** (funções na atividade 9, arrays no final). Na atividade 10, o objetivo era justamente *não* mexer nele.

## 1.4 Objetivo do Projeto Final

O enunciado do Projeto Final pede: "implementar uma extensão de complexidade média ou alta, ou pelo menos três extensões simples que não foram adicionadas na Atividade 10". O grupo escolheu **uma extensão de complexidade média: arrays de inteiros** (a lista de sugestões do professor cita "suporte para arrays de inteiros" entre as de complexidade média).

Além do código, a entrega exige documentação sucinta com cinco itens (como compilar; como executar; como rodar os testes; o grupo; declaração de uso de LLMs), e uma apresentação mostrando o que foi feito desde o Marco I e as extensões implementadas.

**Declaração de uso de LLM** (está no `README.md` da entrega, e é bom todos saberem dizer): o assistente de IA Claude Code foi usado na implementação das atividades 8 a 10 e do Projeto Final (parser, semântica, interpretador, geração de código, testes e documentação), a partir dos enunciados e do código anterior; o grupo revisou e testou os resultados.

---

# 2. O que foi feito, atividade por atividade

## 2.1 Atividade 9 — Fun (a base)

Linguagem com **funções**: parâmetros, variáveis locais, recursão e variáveis globais. Pontos de projeto:

- Uma função tem a forma `fun nome(p1, p2) { var locais...; comandos...; return exp; }`. O `return` é sempre o último elemento, exatamente uma vez. Não existe `return` no meio do código.
- Variáveis locais são declaradas **no início** da função (antes dos comandos).
- Uma função só pode chamar funções **declaradas antes** dela (ou a si mesma). Isso dispensa protótipos e torna a análise semântica de uma passada só. Consequência: **recursão mútua não é aceita** (`par`/`impar` gera erro semântico).
- Chamada de função: argumentos empilhados da **direita para a esquerda**; quem chamou desempilha. Cada ativação tem seu próprio quadro de pilha (por isso a recursão funciona).
- Um ajuste feito depois (auditoria): o interpretador usa a pilha do C++ para recursão do programa Fun; recursão muito profunda (mais de ~15 mil níveis) estourava a pilha só no `--eval`. A solução foi `ensure_big_stack` (seção 6.1). O programa compilado usa a pilha do sistema (8 MB por padrão): também estoura, mas bem mais tarde (um milhão de níveis, por exemplo).

## 2.2 Atividade 10 — açúcar sintático

O enunciado propõe implementar extensões **sem mexer no gerador de código**: o parser reconhece a sintaxe nova, e uma etapa de **desaçucaramento** (*desugaring*) reescreve a árvore para a linguagem original, depois da análise semântica e antes da geração de código. As 10 formas implementadas:

| Açúcar | Vira |
|---|---|
| `v += E` (e `-=`, `*=`, `/=`) | `v = v + (E)` |
| `v++;` / `v--;` | `v = v + 1;` / `v = v - 1;` |
| `A <= B` | `(A > B) == 0` |
| `A >= B` | `(A < B) == 0` |
| `-A` | `0 - A` |
| `!A` | `A == 0` |
| `A && B` | `((A == 0) + (B == 0)) == 0` |
| `A \|\| B` | `((A == 0) + (B == 0)) < 2` |
| `if E { C }` | `if E { C } else { }` |
| `var x;` | `var x = 0;` |
| `for (I; E; P) { C }` | `I; while E { C P }` |

Observação: o `if` sem `else` é completado **no parser** (ele já cria o `If` com o bloco do `else` vazio), enquanto as outras nove são reescritas em `fun_desugar.cpp`. O efeito é o mesmo: depois do desaçucaramento a árvore só tem nós do núcleo.

Três **desvios deliberados** do guia do professor (documentados no README), por corretude:

1. `<=` e `>=`: o guia propõe `(A<B)+(A==B)`, que **repete** `A` e `B`. Em Fun, uma chamada de função pode alterar variáveis globais, então repetir um operando com chamada repetiria o efeito colateral. A forma `(A > B) == 0` avalia cada operando uma única vez (teste `fun_sugar_efeito_unica_vez`).
2. `&&`, `||`, `!`: as fórmulas do guia (`(A+B)==2`, `(A+B)>0`, `1-A`) só funcionam quando os operandos são 0 ou 1. Em Fun, qualquer valor diferente de zero é verdadeiro (`2 && 3` deveria ser verdadeiro). As formas com `(X == 0)` normalizam cada operando e funcionam para qualquer inteiro. Continuam **sem curto-circuito**: os dois operandos são sempre avaliados.
3. `for`: o `I` e o `P` aceitam qualquer atribuição simples (`x = e`, `x op= e`, `x++`, `x--`).

## 2.3 Projeto Final — arrays

Detalhado na seção 8. Resumo: `var a[N];` (global ou local), `a[i]` como expressão, `a[i] = e;` como comando, com verificação de limites em tempo de execução (código de saída 2 e mensagem) e verificação de índice constante fora dos limites em tempo de compilação. Foram alterados: léxico (2 tokens), parser, árvore (2 nós, 1 campo), semântica, interpretador, gerador de código e runtime (`erro_limite`). Nenhuma extensão da atividade 10 foi removida: as duas coisas funcionam juntas (por exemplo, `for (i = 0; i < 10; i++) { a[i] = i * i; }`).

---

# 3. Organização e estrutura do repositório

## 3.1 Árvore de pastas

```
compiladores/
├── README.md              lista as pastas
├── AGENTS.md              guia do repositório (convenções, fluxo, regras de git)
├── CLAUDE.md              regras específicas do assistente (commits, push)
├── .gitignore             ignora bin/ obj/ asm/ de cada pasta e *.zip
├── compiler/              o compilador ATUAL (sempre o mais novo)
│   ├── Makefile
│   ├── README.md
│   ├── include/           fun_ast.hpp  fun_lexer.hpp  fun_parser.hpp
│   │                      fun_semantic.hpp  fun_desugar.hpp  fun_codegen.hpp
│   ├── src/               fun.cpp  fun_lexer.cpp  fun_parser.cpp
│   │                      fun_semantic.cpp  fun_desugar.cpp  fun_codegen.cpp
│   ├── x86-64-linux/runtime.s     rotinas de apoio em assembly
│   └── tests/             programas .fun, geradores .awk e run_fun_tests.sh
├── atv2 ... atv10/        entregas históricas, cada uma autocontida
├── projeto-final/         a entrega do Projeto Final (cópia autocontida de compiler/)
│   └── docs/CC-ProjetoFinal.pdf   o enunciado
└── docs/                  material de apoio (este roteiro); não faz parte de entrega
```

## 3.2 A convenção `atvN/` e `compiler/`

- Cada **`atvN/`** é um registro congelado da entrega daquela atividade: tem tudo para compilar e testar sozinha (`Makefile`, `README.md`, `docs/<enunciado>.pdf`, código e testes). Não se mexe nelas depois de entregues, salvo correção de erro real.
- **`compiler/`** é sempre o estado mais novo, onde o trabalho continua. Ao terminar uma atividade, ela é **consolidada** em `compiler/`: copia-se `include/`, `src/`, `tests/` e `x86-64-linux/`, atualiza-se o `Makefile` e o `README.md`, e confere-se com `diff -r` que a pasta da atividade e `compiler/` têm o mesmo código.
- **`projeto-final/`** segue o mesmo padrão das `atvN/` (autocontida) e tem o mesmo código de `compiler/`.

Por que essa organização? Cada entrega precisa funcionar sozinha para o professor (não pode depender de outra pasta), mas o desenvolvimento precisa de um único lugar vivo para não duplicar trabalho. Daí a pasta "viva" (`compiler/`) mais as "fotografias" (`atvN/`).

## 3.3 Convenções de arquivos

- Prefixo `fun_` em todos os arquivos da linguagem Fun, para conviver com os de outras linguagens (`ec1_...`) sem colisão de nomes.
- Cada etapa tem um par `.hpp` (interface, em `include/`) + `.cpp` (implementação, em `src/`). A árvore (`fun_ast.hpp`) é só cabeçalho.
- Binário: `bin/fun`. Objetos: `obj/`. Assembly gerado: `asm/<nome>.s` (mais `.o` e o executável, quando montados). Essas três pastas são sempre ignoradas pelo git e removidas por `make clean` (as duas primeiras) e `rm -rf asm`.
- Extensão dos programas: `.fun`.
- Mensagens de erro e comentários do código estão em português, sem acentos nas mensagens do compilador (para não depender da codificação do terminal).

## 3.4 Git

- Autoria: somente os alunos; nenhum commit tem `Co-Authored-By` de assistente.
- Commits em português com prefixos `feat(...)`/`fix(...)`; um commit para a pasta da atividade e outro para a consolidação em `compiler/`.
- Push em `main` só com confirmação explícita.

---

# 4. Visão geral: o compilador e como as partes se conectam

## 4.1 O pipeline

```
 arquivo.fun
     │  (texto)
     ▼
┌──────────────┐  vetor de Token          ┌──────────────┐  Programa (AST,
│ ANÁLISE      │ ───────────────────────▶ │ ANÁLISE      │  com nós de açúcar
│ LÉXICA       │   <tipo, lexema, pos>    │ SINTÁTICA    │  e de arrays)
│ fun_lexer    │                          │ fun_parser   │
└──────────────┘                          └──────┬───────┘
                                                 │
                                                 ▼
                                          ┌──────────────┐  só verifica;
                                          │ ANÁLISE      │  não altera a árvore
                                          │ SEMÂNTICA    │
                                          │ fun_semantic │
                                          └──────┬───────┘
                                                 │
                                                 ▼
                                          ┌──────────────┐  reescreve a árvore:
                                          │ DESAÇUCARA-  │  tira os nós de açúcar,
                                          │ MENTO        │  fica só o núcleo
                                          │ fun_desugar  │
                                          └──────┬───────┘
                                                 │ Programa (só núcleo + arrays)
                        ┌────────────────────────┼─────────────────────┐
                        ▼                        ▼                     ▼
                  --tree (imprime)        --eval (interpretador)   --asm
                  Cmd::print              Exp::eval / Cmd::exec    fun_codegen
                                                                       │
                                                                       ▼
                                                              asm/<nome>.s
                                                                       │  as + ld
                                                                       ▼
                                                                  executável
```

Quem orquestra tudo é `src/fun.cpp` (o `main` do compilador). Cada etapa recebe a saída da anterior; se uma etapa encontra erro, o compilador imprime a mensagem (com a **posição em caracteres** no arquivo) e termina com código 1, sem executar as etapas seguintes.

## 4.2 Por que separar assim?

- **Léxico separado da sintaxe**: o parser trabalha com tokens (`Numero`, `Identificador`, `Soma`...), sem se preocupar com espaços, e a gramática fica menor.
- **Semântica separada da sintaxe**: "essa variável foi declarada?" não é problema de gramática (a gramática livre de contexto não consegue dizer isso). É uma verificação com **tabelas de símbolos**, feita depois de a árvore existir.
- **Desaçucaramento antes do código**: o gerador de código e o interpretador só conhecem os nós do núcleo. Adicionar uma extensão simples quase nunca exige mexer neles.
- **Duas formas de executar** (interpretador e assembly) aumentam a confiança: são duas implementações independentes da mesma semântica, e os testes exigem que concordem.

## 4.3 Acompanhando um programa de ponta a ponta

Programa `exemplo.fun`:

```
var a[3];
main {
  a[1] = 5;
  return a[1] + 2;
}
```

**1. Léxico** (`--tokens`): 24 tokens, cada um com tipo, texto e posição:

```
<Var, "var", 0>  <Identificador, "a", 4>  <ColcheteEsq, "[", 5>  <Numero, "3", 6>
<ColcheteDir, "]", 7>  <PontoVirgula, ";", 8>  <Main, "main", 10>  <ChaveEsq, "{", 15>
<Identificador, "a", 19>  <ColcheteEsq, "[", 20>  <Numero, "1", 21>  <ColcheteDir, "]", 22>
<Igual, "=", 24>  <Numero, "5", 26>  <PontoVirgula, ";", 27>  <Return, "return", 31>
<Identificador, "a", 38> ... <Soma, "+", 43>  <Numero, "2", 45>  <PontoVirgula, ";", 46>  <ChaveDir, "}", 48>
```

**2. Sintaxe**: o parser monta a árvore: uma declaração global de array `a` de tamanho 3; o bloco `main` com um comando `AtribIdx` (nome `a`, índice `Const 1`, valor `Const 5`) e a expressão de retorno `OpBin('+', Indice(a, Const 1), Const 2)`.

**3. Semântica**: `a` está na tabela global como array de tamanho 3; o índice constante 1 está dentro de `[0, 3)`; tudo resolvido.

**4. Desaçucaramento**: nada a reescrever aqui (não há açúcar), a árvore passa igual.

**5. `--tree`**:

```
var a[3];
main {
  a[1] = 5;
  return (a[1] + 2);
}
```

**6. `--eval`**: o interpretador executa e imprime `7`.

**7. `--asm`**: o gerador escreve `asm/exemplo.s` (trecho):

```
.section .bss
    .lcomm var_a, 24            # array global: 3 elementos x 8 bytes

.section .text
.globl _start
_start:
    # a[1] = 5;
    mov $1, %rax                # índice em %rax
    cmp $0, %rax                # índice < 0 ?
    jl erro_limite              #   sim: erro de limites
    cmp $3, %rax                # índice >= 3 ?
    jge erro_limite             #   sim: erro de limites
    push %rax                   # guarda o índice
    mov $5, %rax                # valor em %rax
    pop %rbx                    # índice volta em %rbx
    mov %rax, var_a(,%rbx,8)    # var_a[%rbx] = %rax  (cada elemento ocupa 8 bytes)
    # return (a[1] + 2);
    ... (mesma verificação do índice) ...
    mov var_a(,%rax,8), %rax    # %rax = var_a[%rax]
    push %rax
    mov $2, %rax
    mov %rax, %rbx
    pop %rax
    add %rbx, %rax              # 5 + 2
    call imprime_num            # imprime o valor de %rax
    call sair                   # exit(0)
.include "x86-64-linux/runtime.s"
```

**8. Montagem e execução**: `as --64 -o asm/exemplo.o asm/exemplo.s && ld -o asm/exemplo asm/exemplo.o && ./asm/exemplo` imprime `7`.

---

# 5. A linguagem Fun

## 5.1 Gramática completa (EBNF)

```
programa  ::= decl* 'main' '{' cmd* 'return' exp ';' '}'
decl      ::= vardecl | fundecl
vardecl   ::= 'var' id ';'                    # sem inicializador (vale 0): açúcar
            | 'var' id '=' exp ';'
            | 'var' id '[' num ']' ';'        # array de num inteiros (projeto final)
fundecl   ::= 'fun' id '(' arglist? ')' '{' vardecl* cmd* 'return' exp ';' '}'
arglist   ::= id (',' id)*                    # sem vírgula sobrando

cmd       ::= if | while | for | simples ';'
simples   ::= id '=' exp
            | id '[' exp ']' '=' exp          # atribuição a elemento de array
            | id ('+=' | '-=' | '*=' | '/=') exp      # açúcar
            | id '++' | id '--'                         # açúcar
if        ::= 'if' exp bloco ('else' bloco)?           # else opcional: açúcar
while     ::= 'while' exp bloco
for       ::= 'for' '(' simples ';' exp ';' simples ')' bloco   # açúcar
bloco     ::= '{' cmd* '}'                    # as chaves são sempre obrigatórias

exp       ::= and  ('||' and)*                # menor precedência
and       ::= cmp  ('&&' cmp)*
cmp       ::= exp_a (('<' | '>' | '<=' | '>=' | '==') exp_a)*
exp_a     ::= exp_m (('+' | '-') exp_m)*
exp_m     ::= un   (('*' | '/') un)*
un        ::= ('-' | '!') un | prim           # maior precedência
prim      ::= num | id | id '[' exp ']' | '(' exp ')' | id '(' (exp (',' exp)*)? ')'
```

Notas:

- A gramática é escrita **sem recursão à esquerda** (usa repetição `( ... )*`), o que permite análise por **descida recursiva**: uma função do parser para cada regra. A associatividade à esquerda sai do laço (`a - b - c` vira `((a - b) - c)`).
- `id` é uma letra seguida de letras e dígitos (sem `_`). `num` é uma sequência de dígitos. Um número colado numa letra (`237abc`) é erro léxico.
- Palavras reservadas: `var fun main if else while for return`.
- **Não há** comentários, `else if`, `!=`, `%`, strings, `print`, nem `return` dentro de `if`/`while`/`for`.

## 5.2 Regras da linguagem (o que o professor pode perguntar)

1. **Só existe o tipo inteiro de 64 bits.** Não há booleano: comparações dão 1 (verdadeiro) ou 0 (falso); em qualquer condição, **qualquer valor diferente de zero é verdadeiro**.
2. **Variáveis globais** são declaradas no topo, antes das funções que as usam; o inicializador pode chamar funções declaradas antes.
3. **Funções** só enxergam o que foi declarado antes delas (variáveis globais e funções anteriores, e a si mesmas). Dentro de uma função, parâmetros e locais **escondem** globais de mesmo nome.
4. **Declaração antes do uso, sem redeclaração** no mesmo escopo.
5. **`return` é o último elemento** de toda função e do `main`. O `main` não tem `var` (use globais).
6. **Atribuição não cria variável**: o alvo tem que estar declarado, e não pode ser uma função (nem um array inteiro).
7. **Aritmética com sinal e dado de 64 bits**: `+ - *` dão a volta em caso de estouro (como a máquina); divisão é inteira com sinal; **divisão por zero não é tratada** (o assembly e o interpretador recebem SIGFPE; está documentado como limitação).
8. **Ordem de avaliação** (importa quando funções mudam globais): argumentos de chamada da **direita para a esquerda**; em `< > ==` o **operando direito primeiro**; nos outros operadores, esquerda para direita; em `a[i] = e`, o **índice antes do valor**.
9. **O valor retornado pelo `main` é impresso** na saída padrão, seguido de quebra de linha.

---

# 6. Cada parte do compilador, explicada

Convenção desta seção: para cada arquivo, primeiro **o que ele faz**, depois **como funciona** (função por função) e por fim **decisões de projeto** e o que dizer na apresentação. Tamanhos aproximados: `fun.cpp` 195 linhas, lexer 162, AST 419, parser 375, semântica 256, desaçucaramento 117, código 350, runtime 79.

## 6.1 Driver — `src/fun.cpp`

**O que faz:** é o `main` do compilador. Interpreta as opções da linha de comando, lê o arquivo, chama as etapas na ordem do pipeline e decide o que imprimir.

**Como funciona:**

1. **Opções** (combináveis): `--tokens`, `--tree`, `--eval`, `--asm`. Qualquer opção desconhecida, mais de um arquivo ou nenhum arquivo é erro (imprime o uso e sai com 1). **Sem nenhuma opção, equivale a `--asm`.**
2. **`ensure_big_stack`** (só com `--eval`): o interpretador implementa a recursão do programa Fun com a **pilha do próprio C++**. Um programa Fun recursivo com mais de uns 15 mil níveis estouraria a pilha de 8 MB do processo (o programa compilado usa a pilha do sistema, também de 8 MB, mas seus quadros são bem menores: aguenta cerca de 200 mil níveis simples; ver limitações na seção 12). A função lê o limite de pilha (`getrlimit`), sobe o limite "mole" até 1 GB (ou o limite "duro", se menor) com `setrlimit` e **se re-executa** (`execv("/proc/self/exe", argv)`), porque o limite de pilha só vale para um processo novo. Depois da reexecução o limite já está alto e a função retorna sem fazer nada, então não entra em laço. Há um teste com 100 mil níveis de recursão (`5000050000`) e já se testou 1 milhão.
3. **`read_file`** lê o arquivo inteiro numa `std::string`.
4. **Léxico:** `tokenize(source, tokens, lex_error)`. Em erro: `Erro lexico na posicao N: caractere inesperado 'c'` e sai com 1. Com `--tokens`, imprime `<Tipo, "lexema", posicao>` por token.
5. **Sintático:** `parse(tokens, programa, syntax_error)`. Em erro: `Erro sintatico na posicao N: <mensagem>`.
6. **Semântico:** `check_program(programa, semantic_error)`. Em erro: `Erro semantico na posicao N: <mensagem>`.
7. **`desugar(programa)`**: daqui em diante só núcleo.
8. **`--tree`:** imprime `-- arvore (apos desacucaramento) --`; para cada declaração global `d.var.to_string()` (que imprime `var a[3];` ou `var x = 2;`), para cada função `FunDecl::print`, e o bloco `main`.
9. **`--eval`:** monta um mapa `nome → FunDecl*` com todas as funções, o ambiente de globais (`Env`) e o de arrays globais (`Arrs`), e o contexto `Ctx`. Executa, **em ordem**, os inicializadores das variáveis globais (e aloca arrays globais zerados), depois os comandos de `main`, e imprime o valor da expressão final. Captura `ErroLimite` (acesso fora dos limites): imprime `Erro de execucao: ...` em stderr e sai com **código 2**, igual ao assembly. Qualquer outro `runtime_error` sai com 1.
10. **`--asm`:** `generate_assembly_file` escreve `asm/<nome>.s` (cria a pasta `asm/` se preciso) e imprime `Successfully generated: asm/<nome>.s`.

**Códigos de saída:** 0 sucesso; 1 erro de compilação/uso; 2 erro de limites de array em tempo de execução (no programa compilado e no `--eval`).

## 6.2 Análise léxica — `include/fun_lexer.hpp`, `src/fun_lexer.cpp`

**O que faz:** transforma o texto do programa numa sequência de **tokens**. Remove espaços e reconhece números, identificadores, palavras reservadas e operadores.

**Estruturas:**

- `enum class TokenType`: `Numero, Identificador, ParenEsq, ParenDir, ChaveEsq, ChaveDir, Soma, Sub, Mult, Div, Menor, Maior, IgualIgual, PontoVirgula, Virgula, Igual, If, Else, While, Return, Fun, Var, Main, For`, mais os da atividade 10 (`MaisIgual, MenosIgual, VezesIgual, DivIgual, MaisMais, MenosMenos, MenorIgual, MaiorIgual, EE (&&), OuOu (||), Exclama (!)`) e os do projeto final (`ColcheteEsq [`, `ColcheteDir ]`).
- `struct Token { TokenType tipo; std::string lexema; size_t posicao; }`: o texto, e a posição (deslocamento em caracteres a partir do início do arquivo) do primeiro caractere. A posição é usada em todas as mensagens de erro.
- `struct LexError { size_t posicao; char caractere; }`.
- `token_type_name(tipo)` devolve o nome do tipo (usado por `--tokens`).

**`bool tokenize(source, tokens, error)`** percorre o texto com um índice `i`. A cada passo, olha o caractere atual `c`:

1. **Espaço** (espaço, tab, `\n`, `\r`): pula.
2. **Dígito:** consome todos os dígitos. Se logo depois vier uma **letra** (`237axy`), é erro léxico apontando a letra (um número só tem dígitos). Senão, emite `Numero`.
3. **Letra:** consome letras e dígitos (**sem `_`**), obtendo o lexema; compara com as palavras reservadas (`if else while return fun var main for`); se bater, o tipo é a palavra reservada, senão `Identificador`. Isso quer dizer que palavras reservadas **não podem ser nomes** (testado: `var if = 1;` e `fun f(var)` são erros sintáticos).
4. **Operadores de dois caracteres** (*maximal munch*, "a maior correspondência vence"): antes de olhar o caractere sozinho, testa se `c` e o seguinte formam `== += -= *= /= ++ -- <= >= && ||`. Por isso `<=` é um token só, e não `<` seguido de `=`. Esta checagem vem **antes** do `switch` de um caractere.
5. **Operadores e pontuação de um caractere:** `{ } < > ( ) + - * / ; ! , = [ ]`.
6. **Qualquer outro caractere** (incluindo `&` ou `|` sozinhos, `$`, `_`, `#`): erro léxico naquela posição.

**Decisões de projeto e pegadinhas:**

- `x--1` e `--x` são lidos como o token `--` (como em C); para negar duas vezes escreva `- -x`.
- `!=` **não existe**: lê `!` e `=` separados e falha no parser.
- O léxico não sabe nada de gramática: `var 3;` passa pelo léxico (`Var`, `Numero`, `;`) e só o parser reclama.
- O acréscimo de arrays no léxico foram duas linhas no `switch` e dois tipos de token.

## 6.3 Árvore sintática e interpretador — `include/fun_ast.hpp`

**O que faz:** define a **árvore sintática abstrata** (AST) do programa e, ao mesmo tempo, o **interpretador**: cada nó sabe se avaliar (`eval`) ou se executar (`exec`). Os nós também sabem se imprimir (`to_string`, `print`) para a opção `--tree`. É o arquivo central: todas as outras etapas conversam através dele.

### Contexto de execução do interpretador

- `using Env = unordered_map<string, long long>`: nome da variável → valor.
- `using Arrs = unordered_map<string, vector<long long>>`: nome do array → elementos.
- `struct ErroLimite : std::runtime_error`: lançada quando um índice está fora dos limites.
- `struct Ctx` ("contexto"): guarda as funções (`funcs`), as variáveis globais (`globais`), as variáveis **da chamada em andamento** (`locais`, ou `nullptr` fora de funções), os arrays globais (`arr_globais`) e os da chamada em andamento (`arr_locais`).
  - `get(nome)` procura em `locais` primeiro e depois em `globais` (**local esconde global**); `set` idem.
  - `elem(nome, i)` devolve uma referência ao elemento `i` do array `nome` (procura nos arrays locais primeiro, depois nos globais) **depois de verificar** `0 <= i < tamanho`; se falhar, lança `ErroLimite("indice 5 fora dos limites do array 'a' (tamanho 5)")`.

### Expressões (`class Exp`, com `eval(Ctx&)` e `to_string()`)

| Nó | Representa | `eval` |
|---|---|---|
| `Const` | número | devolve o valor |
| `VarRef` | uso de variável (guarda a posição, para erros) | `ctx.get(nome)` |
| `Indice` | `a[i]` (**novo no projeto final**) | `ctx.elem(nome, idx->eval(ctx))` |
| `OpBin` | operação binária; campo `op` | ver abaixo |
| `Unario` | `-A` ou `!A` (açúcar) | lança `logic_error`: nunca deve sobrar depois do desaçucaramento |
| `Call` | chamada `f(args)` | cria um quadro novo e executa a função (ver abaixo) |

**`OpBin`**: o campo `op` é um `char`. Operadores do **núcleo**: `+ - * / < >` e `=` (que representa `==`). Operadores de **açúcar**, só existem até o desaçucaramento: `l` (`<=`), `g` (`>=`), `&` (`&&`), `|` (`||`); se o `eval` receber um desses, lança `logic_error`. O `eval`:

- Para `< > ==`, avalia o **operando direito primeiro**, depois o esquerdo. Para os outros, esquerda e depois direita. Isso reproduz **exatamente** a ordem que o gerador de código usa (seção 6.7), o que só importa quando uma chamada de função muda variáveis globais — mas é essencial para o interpretador e o assembly sempre concordarem.
- `+ - *` fazem a conta em `unsigned long long` e convertem de volta, o que dá a volta no estouro (comportamento definido), como a instrução da máquina; fazer em `long long` seria comportamento indefinido em C++.
- `/` é a divisão inteira do C++ (divisão por zero derruba o programa, como `idiv`).
- `<`, `>`, `==` devolvem 0 ou 1.

**`Call::eval`** (definida no fim do arquivo, porque precisa de `FunDecl`):

1. Procura a função por nome.
2. Avalia os argumentos **da direita para a esquerda** (ordem em que são empilhados no assembly).
3. Cria um `Env locais` e um `Arrs arrays` **novos** (o quadro desta chamada, por isso a recursão funciona: cada ativação tem os seus), coloca os parâmetros em `locais`.
4. Cria um `Ctx novo` apontando para esses.
5. Percorre as declarações locais **em ordem**: se for array, cria `arrays[nome]` com `tam` zeros; senão, avalia o inicializador (que enxerga parâmetros e locais anteriores) e guarda.
6. Executa os comandos e devolve o valor da expressão de retorno.

### Comandos (`class Cmd`, com `exec(Ctx&)` e `print(out, indent)`)

| Nó | Representa | `exec` |
|---|---|---|
| `Atrib` | `x = e;` | `ctx.set(nome, exp->eval(ctx))` |
| `AtribIdx` | `a[i] = e;` (**novo**) | avalia o índice, **verifica os limites**, avalia o valor, grava |
| `If` | `if` com `else` (o `else` pode ser vazio) | executa o bloco `entao` se a condição for diferente de zero, senão `senao` |
| `While` | `while` | repete enquanto a condição for diferente de zero |
| `CompoundAssign`, `IncDec`, `For` | açúcar | lançam `logic_error` |

### Declarações e programa

- `struct Decl { nome; posicao; exp; tam = -1; }` — declaração de variável. `exp` é nulo em `var x;` (até o desaçucaramento) e em arrays. **`tam >= 0` significa array** (`array()`), `-1` escalar. `to_string()` produz `var x = e;` ou `var a[N];`.
- `struct Param { nome; posicao; }`.
- `struct FunDecl { nome; posicao; params; locais (vector<Decl>); comandos (Bloco); retorno (Exp) }` com `print`.
- `struct Declaracao { Decl var; unique_ptr<FunDecl> fun; }` — uma declaração global **na ordem do código-fonte**: se `fun` não for nulo, é uma função; senão, uma variável. A ordem importa: cada declaração só enxerga o que veio antes.
- `struct Programa { declaracoes; comandos (main); exp_final }`.

**Por que `unique_ptr`?** Os nós são polimórficos (`dynamic_cast` é usado nas outras etapas para descobrir o tipo de cada nó), e `unique_ptr` expressa que cada nó pertence ao pai: a árvore é liberada sozinha.

**O que dizer:** "A árvore é o contrato entre as etapas. O parser a constrói, a semântica a percorre, o desaçucaramento a reescreve e o gerador de código e o interpretador a consomem. Os nós de açúcar existem só no começo da vida da árvore; depois do `desugar`, o interpretador e o gerador só veem o núcleo."

## 6.4 Análise sintática — `include/fun_parser.hpp`, `src/fun_parser.cpp`

**O que faz:** lê o vetor de tokens e constrói a árvore, verificando a gramática. É um **analisador de descida recursiva**: para cada regra da gramática há uma função, e a estrutura de chamadas reproduz a estrutura da gramática.

**Mecanismo de erro:** `fail(posicao, mensagem)` lança uma exceção interna `ParseFailure`. `parse()` captura e devolve `false` com o `SyntaxError {posicao, mensagem}`. Assim o parser inteiro não precisa passar códigos de erro: o primeiro erro desfaz as chamadas até o topo.

**Funções auxiliares:**

- `peek(tipo)`: o token atual é desse tipo? (sem consumir). `at_end()`: acabaram os tokens.
- `expect(tipo, msg)`: exige esse token e o consome; senão `fail`. Se o arquivo acabou, a posição do erro é o final do fonte (`source_end_pos`).
- `expect_ident(msg)`: idem para identificador (devolve o token, pois o lexema e a posição são necessários).

**As funções da gramática**, de cima para baixo:

1. **`parse_programa`**: enquanto o próximo token for `var` ou `fun`, lê uma declaração (`parse_vardecl` ou `parse_fundecl`) e a guarda em ordem; depois exige `main`, `{`, os comandos, `return`, a expressão, `;`, `}` e que **não sobre nenhum token** (`token inesperado apos o fim do programa`).
2. **`parse_vardecl`**: depois de `var` e do nome, olha o próximo token:
   - `[` → **array**: exige um `Numero` (o tamanho; senão "esperava o tamanho do array"), converte com `stoll` (falha se não couber em 64 bits), exige `]` e `;`. **Não há inicializador** (`var a[3] = 1;` dá "array nao tem inicializador").
   - `;` → `var x;` (guarda `exp` nulo: o `desugar` põe o 0).
   - senão exige `=`, a expressão e `;`.
3. **`parse_fundecl`**: `fun`, nome, `(`, lista de parâmetros (identificadores separados por vírgula; **vírgula sobrando é erro**), `)`, `{`, **todas as `var` primeiro**, depois os comandos; se aparecer `var` depois de um comando, erro ("declaracoes 'var' devem vir antes dos comandos"); depois `return`, expressão, `;`, `}`.
4. **`parse_comandos`**: continua enquanto o próximo token puder **começar um comando** (`if`, `while`, `for` ou identificador). Para no primeiro que não puder (o chamador decide se é `return` ou `}`).
5. **`parse_bloco`**: `{` comandos `}`. As **chaves são obrigatórias** (isso elimina o problema do "else pendente"). Se aparecer `return` dentro, a mensagem diz que `return` não é um comando.
6. **`parse_cmd`**:
   - `if`: lê a condição (expressão), o bloco; se o próximo for `else`, lê o bloco do `else`; senão deixa o `senao` vazio (isto é o açúcar do `if` sem `else`, feito aqui).
   - `while`: condição e bloco.
   - `for`: `(` `parse_simples` `;` expressão `;` `parse_simples` `)` bloco → nó `For`.
   - senão: `parse_simples` seguido de `;`.
7. **`parse_simples`** (um "comando simples" sem o `;`, usado também no cabeçalho do `for`): lê um identificador e decide pela continuação:
   - `[` → `a[idx] = exp` → nó `AtribIdx`. Se vier outra coisa depois do `]` (como `+=` ou `++`), a mensagem explica que só atribuição simples é permitida em elemento de array.
   - `++` ou `--` → `IncDec`.
   - `+=`, `-=`, `*=`, `/=` → `CompoundAssign`.
   - `=` → `Atrib`.
8. **Expressões, da menor para a maior precedência** (cada função chama a de precedência imediatamente maior):
   - `parse_exp`: `parse_and ('||' parse_and)*` → `OpBin('|')`.
   - `parse_and`: `parse_cmp ('&&' parse_cmp)*` → `OpBin('&')`.
   - `parse_cmp`: `parse_exp_a (('<'|'>'|'<='|'>='|'==') parse_exp_a)*`.
   - `parse_exp_a`: `parse_exp_m (('+'|'-') parse_exp_m)*`.
   - `parse_exp_m`: `parse_unario (('*'|'/') parse_unario)*`.
   - `parse_unario`: se vier `-` ou `!`, consome e chama a si mesma (então `- -x` e `!!x` funcionam) → `Unario`; senão `parse_prim`.
   - `parse_prim`: um número (`Const`; falha se não couber em 64 bits); um identificador, olhando o **próximo** token: `(` → chamada de função (lê os argumentos separados por vírgula, sem vírgula sobrando), `[` → **`Indice`** (lê a expressão do índice e exige `]`), senão `VarRef`; ou `(` expressão `)`.

   Cada nível usa um **laço `while`** que cria os nós acumulando para a esquerda: `1 - 2 - 3` vira `((1 - 2) - 3)`. A precedência sai da profundidade: `*` fica mais fundo na árvore do que `+`, então executa antes.

**Exemplo de árvore:** `2 + 3 * 4` → `OpBin('+', Const 2, OpBin('*', Const 3, Const 4))`; `(2 + 3) * 4` → `OpBin('*', OpBin('+', ...), Const 4)`.

**Mensagens de erro típicas:** `esperava ';' apos a atribuicao`; `esperava 'var', 'fun' ou 'main'`; `declaracoes 'var' devem vir antes dos comandos`; `esperava ']' apos o indice`; `esperava um numero, identificador ou '(', encontrado ';'`.

**O que dizer:** "Cada regra da gramática virou uma função. A precedência é a ordem em que as funções chamam umas às outras, e a associatividade à esquerda vem do laço. As extensões da atividade 10 e os arrays foram adicionados como novos casos nessas funções, sem mudar a estrutura."

## 6.5 Análise semântica — `include/fun_semantic.hpp`, `src/fun_semantic.cpp`

**O que faz:** percorre a árvore já pronta e verifica o que a gramática não consegue: **os nomes foram declarados antes de usados? São do tipo certo (variável, função, array)? A chamada tem o número certo de argumentos? Os arrays são usados corretamente?** Não altera a árvore. Devolve `true`, ou `false` com um `SemanticError {posicao, mensagem}`.

**Estruturas:**

- `Simbolo { bool funcao; size_t aridade; long long tam = -1; }` — entrada da **tabela global**: função (com o número de parâmetros) ou variável; `tam >= 0` marca um array global.
- `Globais = unordered_map<string, Simbolo>`.
- `Locais = unordered_map<string, long long>` — a **tabela local** de uma função (parâmetros e variáveis locais): nome → tamanho do array, ou `-1` para escalar.
- `Escopo { const Globais& globais; const Locais* locais; }` — onde os nomes são resolvidos: primeiro a tabela local (que é `nullptr` dentro do `main` e nos inicializadores globais), depois a global. É assim que **local esconde global**.
- `kTamanhoMaximo = 100000`: tamanho máximo de array (um array local vive na pilha, 8 bytes por elemento; 100000 elementos são 800 KB, que cabem na pilha).
- Erros usam uma exceção interna `CheckFailure`, como no parser: o primeiro erro desfaz tudo.

**`check_program`** percorre as declarações globais **na ordem do arquivo**:

- Para uma **função**: verifica se o nome já existe ("ja foi declarado"); **insere a função na tabela global antes de analisar o corpo** (por isso a recursão direta funciona, mas a mútua não: `par` chamando `impar` ainda não declarada dá "funcao 'impar' nao foi declarada"); chama `check_funcao`.
- Para uma **variável**: analisa o inicializador (que só enxerga o que veio antes, então `var a = a + 1;` global dá erro), valida o tamanho se for array (`check_tamanho`: entre 1 e 100000), verifica redeclaração e insere na tabela com seu tamanho (ou -1).
- No fim, analisa os comandos de `main` e a expressão final com o escopo global.

**`check_funcao`:** cria a tabela local; insere cada parâmetro (parâmetro repetido é erro); para cada variável local, **primeiro** analisa o inicializador e **depois** insere o nome na tabela (por isso uma local só fica visível depois do próprio inicializador: `var x = x + 1;` usa o `x` global ou dá erro de não declarada) e verifica redeclaração; depois analisa os comandos e o retorno.

**`check_exp`** (expressões), por tipo de nó:

- `VarRef`: tem que estar na tabela local ou na global; **não pode ser função** ("'f' e uma funcao, nao uma variavel") **nem array** ("array 'a' precisa de indice: a[i]"). Isso impede usar um array sem índice em expressões e como argumento de função.
- `Indice` (**arrays**): `tamanho_array` resolve o nome (local antes de global) e garante que **é um array** (senão "'x' nao e um array"; função: "e uma funcao, nao um array"; não declarado: "array 'a' nao foi declarado"); analisa a expressão do índice; e `check_indice_constante`: se o índice for um **número literal** (ou `-` número literal), confere `0 <= v < tamanho` **em tempo de compilação**.
- `OpBin`, `Unario`: analisa os filhos. `Const`: nada.
- `Call`: o nome tem que ser função (não variável local nem global, não indefinida), com **exatamente** a aridade declarada ("funcao 'f' espera 2 argumento(s), recebeu 1"); analisa cada argumento.

**`check_cmd`** (comandos):

- `Atrib`, `CompoundAssign`, `IncDec`: `check_alvo` — o alvo tem que ser uma variável declarada, **não função e não array** ("array 'a' nao pode receber atribuicao: use a[i] = ..."). Assim `a++` ou `a = 1` com `a` array dá erro semântico (note que `a[0]++` nem chega aqui: é erro sintático).
- `AtribIdx`: resolve o array, analisa o índice, o índice constante e o valor.
- `For`, `If`, `While`: analisa condição(ões) e blocos.

**Decisões de projeto (para defender):**

- Declaração antes do uso em uma única passada: simples, sem protótipos; a desvantagem (sem recursão mútua) está documentada e o professor, no enunciado da atividade 9, descreve a regra assim.
- Redeclarar no mesmo escopo é erro (em C seria permitido em alguns casos); um nome local pode repetir um nome global (esconde).
- A semântica roda **antes** do desaçucaramento: assim as mensagens de erro falam da sintaxe que o programador escreveu (`x +=`, `for`), não de uma reescrita interna.

## 6.6 Desaçucaramento — `include/fun_desugar.hpp`, `src/fun_desugar.cpp`

**O que faz:** transforma a árvore, **trocando cada nó de açúcar por nós do núcleo**. É uma única função pública, `void desugar(Programa&)`. Roda **depois da semântica** (já sabemos que o programa é válido) e **antes** do interpretador e do gerador (que só conhecem o núcleo). É a técnica central da atividade 10.

**Funções auxiliares** (num namespace anônimo):

- `konst(v)`: cria `Const(v)`. `bin(op, a, b)`: cria `OpBin`.
- `eh_zero(x)`: cria `x == 0`, o "não lógico" de qualquer inteiro (1 se zero, 0 se diferente).

**`exp(e)`** reescreve uma expressão **recursivamente** (filhos primeiro) e devolve a nova:

| Entrada | Saída | Comentário |
|---|---|---|
| `Call` | a mesma chamada, argumentos reescritos | |
| `Indice` | o mesmo, com o índice reescrito | (projeto final) |
| `Unario('-', A)` | `0 - A` | |
| `Unario('!', A)` | `A == 0` | |
| `A <= B` | `(A > B) == 0` | A e B uma vez só |
| `A >= B` | `(A < B) == 0` | |
| `A && B` | `((A == 0) + (B == 0)) == 0` | ambos verdadeiros: soma 0 |
| `A \|\| B` | `((A == 0) + (B == 0)) < 2` | |
| operador do núcleo | o mesmo nó, filhos reescritos | |

**Por que as fórmulas lógicas funcionam para qualquer inteiro:** `(A == 0)` vale 1 se `A` é falso e 0 se `A` é verdadeiro. `(A == 0) + (B == 0)` conta **quantos** dos dois são falsos (0, 1 ou 2).
- `A && B` é verdadeiro só quando nenhum é falso, isto é, quando a soma é 0 → `soma == 0`.
- `A || B` é verdadeiro quando pelo menos um é verdadeiro, isto é, quando **não** os dois são falsos → `soma < 2`.
Isso respeita "qualquer valor diferente de zero é verdadeiro" (a fórmula do guia `(A+B)==2` falharia para `2 && 3`, por exemplo, que daria `5 == 2`).

**`cmd(c, out)`** reescreve **um comando** acrescentando o resultado em `out` (um bloco). Pode produzir **vários** comandos, como no `for`:

| Entrada | Saída |
|---|---|
| `Atrib` | com a expressão reescrita |
| `AtribIdx` | com índice e valor reescritos |
| `CompoundAssign` (`v op= E`) | `v = v op (E)`: constrói `Atrib(v, OpBin(op, VarRef(v), exp(E)))`. Como a transformação é feita **na árvore**, a precedência de `E` se mantém (`x *= y + 7` vira `x = x * (y + 7)`, e não `x * y + 7`) |
| `IncDec` | `v = v + 1` / `v = v - 1` |
| `If` | reescreve a condição e os dois blocos |
| `While` | idem |
| `For` (`for (I; E; P) { C }`) | `I; while E { C P }`: reescreve `I` direto no bloco de saída, reescreve `C`, **acrescenta `P` ao fim do corpo** e cria o `While` |

**`decl(d)`**: se for array, não faz nada (sem inicializador); se `exp` for nulo (`var x;`), põe `Const(0)`; senão reescreve a expressão.

**`desugar`**: percorre todas as declarações (locais e corpo de cada função, retorno), depois os comandos e a expressão de retorno do `main`.

**O `if` sem `else`** já é completado pelo parser. A tabela de açúcar no README lista 10 linhas; a justificativa é que o efeito (o `If` chega ao interpretador e ao gerador com `senao` vazio) é o mesmo.

**Como testamos o desaçucaramento:** os testes `fun_arvore_*` comparam o `--tree` do programa com açúcar **com** o `--tree` do mesmo programa escrito à mão no núcleo (arquivos `.core.fun`). Se a saída é idêntica, a transformação está exatamente certa. Mais 40 pares aleatórios de programas (com açúcar × núcleo) têm que dar o mesmo resultado (seção 9).

**O que dizer:** "O desaçucaramento é um passe que percorre a árvore e troca cada nó de açúcar pela sua definição. Depois dele o gerador de código não sabe que a linguagem tem `for` ou `&&`. Isso mostra que a atividade 10 não exigiu nenhuma mudança no gerador, como o professor pediu."

## 6.7 Geração de código — `include/fun_codegen.hpp`, `src/fun_codegen.cpp`

**O que faz:** percorre a árvore (já desaçucarada) e escreve o assembly. Usa a classe `Gerador`, com uma função por tipo de nó. Duas funções públicas: `generate_program(programa, out)` (escreve num stream) e `generate_assembly_file` (decide o nome `asm/<nome>.s`, cria a pasta e escreve).

### Ideia central: o esquema de pilha

**O resultado de toda expressão fica em `%rax`.** Nenhum registrador guarda um valor "vivo" durante o cálculo de uma subexpressão: valores intermediários vão para a **pilha** (`push`/`pop`). Por isso uma chamada de função pode aparecer em qualquer lugar de uma expressão (a função usa `%rax`, `%rbx`, ... à vontade, e nada importante está em registrador).

Sintaxe do assembly (AT&T): `instrução origem, destino`; `$5` é constante; `%rax` é registrador; `var_x` sem `$` é o **conteúdo** da memória nesse rótulo; `8(%rbp)` é a memória em `%rbp + 8`; `base(,%rax,8)` é o endereço `base + %rax * 8`.

Registradores: `%rax` resultado; `%rbx` segundo operando; `%rcx` resultado de comparação (e contador do `rep stosq`); `%rdx` extensão de sinal da divisão; `%rdi` destino de `rep stosq`; `%rsp` topo da pilha; `%rbp` base do quadro da função.

### Esquemas por nó

**Constante:** `mov $valor, %rax`.

**Variável** (`ler`): global → `mov var_x, %rax`; local ou parâmetro → `mov deslocamento(%rbp), %rax`. O gerador mantém `offsets_` (nome → deslocamento) da função em geração; se o nome está lá é local/parâmetro, senão é global.

**Operação aritmética** (`+ - *`):

```
<código do operando esquerdo>    # resultado em %rax
push %rax                         # guarda
<código do operando direito>      # resultado em %rax
mov %rax, %rbx                    # direito em %rbx
pop %rax                          # esquerdo volta para %rax
add %rbx, %rax                    # (ou sub, imul)   %rax = %rax op %rbx
```

**Divisão:** igual, mas termina com `cqo` (estende o sinal de `%rax` para `%rdx`, pois `idiv` divide o par `%rdx:%rax`) e `idiv %rbx`; o quociente fica em `%rax`.

**Comparação** (`<`, `>`, `==`): **o operando direito é calculado primeiro**:

```
<código do direito>; push %rax
<código do esquerdo>              # esquerdo em %rax
pop %rbx                          # direito em %rbx
xor %rcx, %rcx                    # %rcx = 0
cmp %rbx, %rax                    # compara %rax (esquerdo) com %rbx (direito)
setl %cl                          # (setg para >, setz para ==): %cl = 1 se verdadeiro
mov %rcx, %rax                    # resultado 0 ou 1
```

(O motivo da ordem "direito primeiro" é só simplicidade do esquema; o interpretador copia a mesma ordem para dar sempre o mesmo resultado.)

**Atribuição:** `<código da expressão>` e depois `guardar`: `mov %rax, var_x` ou `mov %rax, deslocamento(%rbp)`.

**`if E { C1 } else { C2 }`** (rótulos únicos `Lfalso<n>`, `Lfim<n>`, com um contador `rotulos_` para o programa inteiro):

```
<código de E>
cmp $0, %rax
jz Lfalso<n>        # zero = falso: pula o 'então'
<código de C1>
jmp Lfim<n>
Lfalso<n>:
<código de C2>
Lfim<n>:
```

**`while E { C }`:**

```
Linicio<n>:
<código de E>
cmp $0, %rax
jz Lfim<n>
<código de C>
jmp Linicio<n>
Lfim<n>:
```

### Funções e chamadas

**Chamada `f(a1, ..., an)`:** empilha os argumentos **do último para o primeiro** (cada um: código + `push %rax`), `call fun_f`, e depois **quem chamou** remove os argumentos: `add $8n, %rsp`. O resultado volta em `%rax`.

**Quadro de uma função com `L` posições locais** (uma por variável escalar e N por array de N elementos):

```
endereços altos
   argumento n-1
   ...
   argumento 0         ←  8L + 16 (%rbp)
   endereço de retorno ←  8L + 8
   %rbp salvo          ←  8L
   posição L-1
   ...
   posição 0           ←  0(%rbp)  (= %rsp depois do prólogo)
endereços baixos
```

**Prólogo:** `push %rbp` ; `sub $8L, %rsp` ; `mov %rsp, %rbp`. Note que aqui `%rbp` aponta para o **menor** endereço do quadro (diferente do `mov %rsp,%rbp` antes do `sub` das convenções de C); isso deixa os deslocamentos das locais **positivos**: a local `i` está em `8*i(%rbp)` e o parâmetro `j` em `8*L + 16 + 8*j(%rbp)`. **Corpo:** inicializa as locais em ordem, executa os comandos, calcula o retorno em `%rax`. **Epílogo:** `add $8L, %rsp` ; `pop %rbp` ; `ret`.

Exemplo real (`fun fat(n)`, uma local `r`, L = 1): o parâmetro `n` está em `24(%rbp)` (8·1+16), a local `r` em `0(%rbp)`.

**Recursão** funciona porque cada chamada cria o seu próprio quadro na pilha e o endereço de retorno é empilhado pelo `call`.

### Arrays (projeto final)

- **Array global:** `.lcomm var_a, 8*N` (reserva `8N` bytes zerados na seção `.bss`).
- **Array local:** ocupa `N` posições **consecutivas** do quadro; o primeiro elemento está em `B(%rbp)` e o elemento `i` em `B + 8*i`. Na entrada da função as posições são **zeradas** com `lea B(%rbp), %rdi ; mov $N, %rcx ; xor %rax, %rax ; rep stosq` (a instrução `rep stosq` grava `%rax` em `N` posições seguidas a partir de `%rdi`).
- **Verificação de limites** (`checar`), com o índice já em `%rax`: `cmp $0, %rax ; jl erro_limite ; cmp $N, %rax ; jge erro_limite`. Um único `jl` e um único `jge` cobrem índice negativo e índice `>= N`.
- **Leitura `a[i]`:** código do índice; verificação; `mov var_a(,%rax,8), %rax` (global) ou `mov B(%rbp,%rax,8), %rax` (local).
- **Escrita `a[i] = e`:** código do índice; verificação; `push %rax` (guarda o índice); código de `e`; `pop %rbx` (índice em `%rbx`); `mov %rax, var_a(,%rbx,8)` (ou `B(%rbp,%rbx,8)`). A **verificação acontece antes de calcular `e`**: um programa com índice inválido não executa os efeitos colaterais do valor (teste `fun_arr_erro_escrita_antes_valor`).
- Dois mapas no gerador: `globais_` (nome → tamanho dos arrays globais) e `locais_arr_` (nome → deslocamento da primeira posição e tamanho, para a função em geração). `elemento(nome, reg)` consulta primeiro os locais, depois os globais, emite a verificação e devolve o operando de memória.

### Estrutura do programa gerado

1. Cabeçalho (comentário), `.section .bss` com um `.lcomm var_<nome>, 8` por variável global (ou `8*N` por array).
2. `.section .text`, `.globl _start`, `_start:`. Os **inicializadores das variáveis globais** rodam em ordem (arrays são pulados: a `.bss` já é zero); depois o código do `main`; depois a expressão de retorno, `call imprime_num`, `call sair`.
3. O código de cada função, com rótulo `fun_<nome>:`.
4. `.include "x86-64-linux/runtime.s"`: o runtime é incluído no mesmo arquivo. **O caminho é relativo**, por isso o `.s` precisa ser montado a partir da pasta do projeto (os scripts e o README mostram o comando).

**Prefixos `fun_` e `var_`:** garantem que um identificador do programa nunca colida com um rótulo do runtime (`buffer`, `sair`, `imprime_num`) ou do gerador (`Lfim0`, `Linicio3`). O teste `fun_nomes_runtime` usa justamente esses nomes.

**Comentários no assembly:** o gerador escreve uma linha `# ...` antes de cada comando e de cada declaração com o código-fonte em forma de árvore; isso ajuda a ler o `.s`.

**O que dizer:** "O gerador é um tradutor dirigido pela árvore: um esquema para cada tipo de nó, sempre devolvendo em `%rax`. Para arrays, só acrescentamos dois esquemas (`Indice` e `AtribIdx`), a reserva de espaço e a rotina de erro. A aritmética, as condições e as chamadas continuam como antes."

## 6.8 Runtime — `x86-64-linux/runtime.s`

Rotinas em assembly que o programa compilado usa. Não há biblioteca C: tudo é feito com **chamadas de sistema** (`syscall`) do Linux x86-64.

- **`imprime_num`:** imprime o inteiro de `%rax` em decimal com `\n` ao final. Algoritmo: um buffer de 21 bytes (`.lcomm buffer, 21`; 20 dígitos cabem em 64 bits com sinal, mais o `\n`); escreve a quebra de linha na posição 20 e vai **preenchendo de trás para frente**: divide por 10 com `cqo`/`idiv` (resto = dígito), soma `0x30` ('0') e grava; repete até o quociente zerar. Trata o **zero** como caso especial e o **negativo** (marca com `%r10`, troca o sinal com `neg` e põe `-` no início). No fim, `syscall` 1 (`write`) no descritor 1 (stdout) com o endereço do primeiro dígito e o tamanho (`%r9`).
- **`sair`:** `syscall` 60 (`exit`) com código 0.
- **`erro_limite`** (projeto final): chamada quando uma verificação de índice falha. Escreve a mensagem `Erro de execucao: indice de array fora dos limites` no descritor 2 (**stderr**) com `write` (a mensagem está na seção `.rodata`, o tamanho vem de `.equ msg_limite_len, . - msg_limite`) e termina com `exit(2)`.

## 6.9 Makefile

- Compilador `g++`, flags `-Wall -Wextra -std=c++17 -Iinclude`. **Sem nenhum warning** (todas as pastas foram verificadas).
- `make` compila cada `src/*.cpp` em `obj/*.o` e liga em `bin/fun`. `make clean` remove `bin/` e `obj/`.
- Em `compiler/` e `projeto-final/` a lista de objetos é explícita (`fun.o fun_lexer.o fun_parser.o fun_semantic.o fun_desugar.o fun_codegen.o`).

---

# 7. Interpretador e assembly: por que dão o mesmo resultado

O interpretador (`eval`/`exec` na árvore) e o gerador de código são **duas implementações independentes da mesma semântica**. Cada teste de valor roda as duas e compara. Para isso elas precisam concordar em tudo que a linguagem define, inclusive nos pontos sutis:

| Ponto | Regra comum |
|---|---|
| Ordem dos argumentos de chamada | direita para a esquerda |
| Ordem em `< > ==` | operando direito primeiro |
| Ordem em `+ - * /` | esquerda, depois direita |
| `a[i] = e` | índice (e verificação) antes do valor |
| Estouro de `+ - *` | dá a volta em 64 bits (cast para `unsigned` no interpretador) |
| Condições | zero é falso; qualquer outro é verdadeiro |
| Variáveis locais | cada chamada tem as suas; local esconde global |
| Array local | zerado a cada chamada |
| Índice fora dos limites | mensagem em stderr e código de saída 2 |
| Divisão por zero | indefinido nos dois (SIGFPE) |

Onde as duas **não** são iguais: o interpretador usa a pilha do C++ (por isso `ensure_big_stack`), e a mensagem de limites do interpretador é mais detalhada (`indice 5 fora dos limites do array 'a' (tamanho 5)`) do que a do assembly (que não sabe o nome do array). O teste confere só o código 2 e o trecho "fora dos limites".

Esse é o motivo pelo qual os testes de valor funcionam como **oráculo**: se as duas implementações, escritas de formas diferentes, derem o mesmo número, é muito improvável que ambas estejam erradas do mesmo jeito; e os valores esperados ainda foram calculados à parte em Python.

---

# 8. O Projeto Final: arrays de inteiros

## 8.1 O que foi pedido e o que escolhemos

O enunciado pede uma extensão de complexidade média ou alta, ou três simples. Escolhemos **arrays de inteiros** (complexidade média). Motivos:

- **É fácil de explicar e de demonstrar**: `a[i]` todo mundo entende; os programas de demonstração (crivo, ordenação, Fibonacci com tabela) são clássicos.
- **Atravessa todo o compilador**: exige mexer em léxico, parser, árvore, semântica, interpretador, geração de código e runtime. Isso mostra que entendemos todas as etapas, e não só uma.
- **Muda a geração de código de verdade**: precisa de memória indexada e de espaço variável no quadro de função. Não dá para fazer por açúcar sintático (diferente da atividade 10).
- **Combina com o que já existia**: continua valendo tudo da atividade 10 dentro dos índices e dos operandos.

## 8.2 A extensão, em uma tela

```
var v[10];                  # declaração: global, ou local (no início de uma função)
v[i] = v[i - 1] + 2;        # escrita: o índice pode ser qualquer expressão
return v[3] * 2;            # leitura: é uma expressão como outra qualquer
```

Regras:

1. `var nome[N];` com `N` um **número literal** entre 1 e 100000; todas as posições começam em **0**; sem inicializador.
2. `a[i]` é lido em qualquer expressão; `a[i] = e;` é um comando. O índice é uma expressão qualquer (variável, soma, **outro elemento de array**, chamada de função).
3. **Limites verificados em tempo de execução**: antes de cada leitura/escrita confere `0 <= i < N`. Se falhar, escreve `Erro de execucao: ...` em stderr e termina com **código 2**. O interpretador faz o mesmo.
4. Um **índice constante** inválido (`a[5]` com `N = 5`, `a[-1]`) é **erro semântico**, na compilação.
5. **Local esconde global**, como para variáveis; um array local volta a ser **zerado a cada chamada** da função (e cada chamada recursiva tem o seu).
6. **Um array só se usa com índice**: não se atribui (`a = 1`), não se passa como argumento (`f(a)`), não se usa sem índice em expressão; um escalar não pode ser indexado (`x[0]`), nem uma função.
7. `a[i] += e`, `a[i]++` **não existem** (`a[i] = a[i] + e;`) e arrays não têm inicializador.

## 8.3 Como foi feito, etapa por etapa

A ordem de trabalho foi a ordem do pipeline, testando a cada passo.

**1. Léxico** (`fun_lexer`): dois novos tipos de token, `ColcheteEsq` e `ColcheteDir`; duas linhas no `switch` de caracteres simples; dois casos em `token_type_name`.

**2. Árvore** (`fun_ast.hpp`):
- Novo nó de expressão **`Indice { nome, posicao, idx }`**, cujo `eval` é `ctx.elem(nome, idx->eval(ctx))`.
- Novo nó de comando **`AtribIdx { nome, posicao, idx, exp }`**: avalia o índice, **verifica os limites** (chama `ctx.elem` só para isso), avalia o valor e grava.
- `Decl` ganhou o campo **`tam`** (`-1` = escalar; `>= 0` = array) e os métodos `array()` e `to_string()`.
- O contexto do interpretador ganhou `Arrs arr_globais` e `Arrs* arr_locais`, e a função `elem(nome, i)` com a verificação, mais a exceção `ErroLimite`.
- `Call::eval` agora cria também um `Arrs arrays` por chamada e zera os arrays locais ao declarar.

**3. Parser** (`fun_parser`): três lugares.
- `parse_vardecl`: depois do nome, `[` número `]` `;` (e mensagens de erro específicas, como "array nao tem inicializador").
- `parse_simples`: depois do nome, se vier `[`, lê o índice, `]`, exige `=` e o valor, e cria um `AtribIdx`.
- `parse_prim`: depois de um identificador, se vier `[`, lê o índice e `]` e cria um `Indice`.

**4. Semântica** (`fun_semantic`):
- A tabela local passou de **conjunto de nomes** para **mapa nome → tamanho** (`-1` = escalar); `Simbolo` ganhou `tam`.
- Novas funções: `tamanho_array` (resolve o nome e garante que é array), `check_indice_constante` (índice literal fora dos limites), `check_tamanho` (1 a 100000).
- `check_exp` rejeita `VarRef` de array; `check_alvo` rejeita atribuição a array; `Indice` e `AtribIdx` têm seus casos.

**5. Desaçucaramento** (`fun_desugar`): `exp` percorre o índice de `Indice`; `cmd` reescreve índice e valor de `AtribIdx`; `decl` ignora arrays. (O desaçucaramento **não transforma** arrays; ele só precisa continuar descendo pelas subexpressões, para que `a[-i]` ou `a[i <= 3]` também sejam reescritos.)

**6. Geração de código** (`fun_codegen`): novos esquemas descritos em 6.7: `.lcomm 8*N`, quadro com `N` posições, `rep stosq`, `checar`, `elemento`. A aritmética de endereços usa o modo de endereçamento indexado do x86 (`base(,%indice,8)`), que multiplica o índice por 8 sem custo extra.

**7. Runtime** (`runtime.s`): a rotina `erro_limite` e a mensagem em `.rodata`.

**8. Testes:** valores esperados calculados em Python, erros de limites, erros de compilação, gerador aleatório, mutação, sanitizers (seção 9).

## 8.4 Decisões de projeto (e por quê)

| Decisão | Alternativa descartada | Motivo |
|---|---|---|
| Tamanho fixo, literal, na declaração | Tamanho dinâmico (`var a[n]`) | O espaço de um array global é reservado na compilação; um array local precisa de tamanho conhecido para o quadro da função e para os deslocamentos de parâmetros (que dependem de `L`). |
| Tamanho máximo 100000 | Sem limite | Array local vive na pilha (8 MB por padrão): 100000 × 8 bytes = 800 KB cabe com folga, inclusive em recursão rasa. Evita estouro silencioso de pilha. |
| Verificação de limites em tempo de execução | Sem verificação (como C) | Segurança e previsibilidade: o interpretador e o assembly concordam em **todos** os programas, mesmo os errados. Custo: 4 instruções por acesso. |
| Verificação de índice constante também na compilação | Só em tempo de execução | Detecta o erro mais cedo, com a posição no fonte. |
| Índice avaliado antes do valor em `a[i] = e` | Valor antes | Ordem natural, esquerda para direita; o interpretador e o assembly usam a mesma. |
| Elemento de 8 bytes | Menor | Mesmo tamanho de todos os inteiros da linguagem; permite o escalonamento `*8` do hardware. |
| Array local zerado na entrada | Lixo da pilha | Coerente com globais (zerados pela `.bss`) e com `var x;` (vale 0); torna os programas determinísticos. |
| Sem passar array como argumento | Passar o endereço (referência) | Exigiria um "tipo" de parâmetro (referência) e checagem de tipos em chamadas; fica como trabalho futuro. Arrays globais já são acessíveis de dentro de qualquer função. |
| `a[i] += e` e `a[i]++` fora | Desaçucarar duplicando o índice | `a[f()] += 1` repetiria o efeito colateral de `f()`; fazer certo exigiria clonar a árvore ou uma variável temporária. |

## 8.5 Exemplo detalhado: array local em uma função

Fonte:

```
fun f(k) {
  var v[3];
  var x = 7;
  v[k] = x;
  return v[k];
}
main { return f(2); }
```

Quadro da função: `v` ocupa 3 posições (0, 8, 16), `x` a posição 24: **L = 4**, então o prólogo faz `sub $32, %rsp`. O parâmetro `k` está em `8*4 + 16 = 48(%rbp)`.

```
fun_f:
    push %rbp
    sub $32, %rsp
    mov %rsp, %rbp
    lea 0(%rbp), %rdi          # v[3]: zera as 3 posições
    mov $3, %rcx
    xor %rax, %rax
    rep stosq
    mov $7, %rax               # var x = 7;
    mov %rax, 24(%rbp)
    mov 48(%rbp), %rax         # v[k] = x;  índice = parâmetro k
    cmp $0, %rax
    jl erro_limite
    cmp $3, %rax
    jge erro_limite
    push %rax                  # guarda o índice
    mov 24(%rbp), %rax         # valor = x
    pop %rbx                   # índice em %rbx
    mov %rax, 0(%rbp,%rbx,8)   # v[%rbx] = x
    mov 48(%rbp), %rax         # return v[k];
    ... (verificação) ...
    mov 0(%rbp,%rax,8), %rax
    add $32, %rsp
    pop %rbp
    ret
```

Pontos para destacar: o `x` ficou **depois** do array no quadro (deslocamento 24), e o parâmetro continua certo (48) porque `L` conta as 3 posições do array; o teste `fun_arr_param_apos_locais` cobre exatamente isso (escalares e arrays intercalados com dois parâmetros).

## 8.6 Limitações e trabalho futuro (para responder "e se...?")

- Passar arrays para funções (por referência: o endereço do array) e arrays multidimensionais (hoje, índice linear `i*3 + j`, como o teste de matrizes).
- `a[i] += e` e `a[i]++`.
- Tamanho dinâmico (exigiria alocação em tempo de execução).
- Comprimento do array como valor da linguagem (`len(a)`).
- A mensagem de erro do assembly não diz o nome do array nem o índice (o interpretador diz); poderia passar essas informações para `erro_limite`.

---

# 9. Os testes: como funciona cada um

## 9.1 O script: `tests/run_fun_tests.sh`

Um único script (shell POSIX), executado de dentro da pasta do projeto depois do `make`. Ele **não precisa de nenhum framework**: usa o próprio compilador, `as`, `ld` e `awk`. Termina com `Todos os testes passaram.` (código 0) ou `HOUVE FALHAS.` (código 1), e cada verificação imprime uma linha `ok ...` ou `FAIL ...`. Total atual: **369 verificações**, todas passando.

**Funções auxiliares do script:**

- **`run_asm arquivo.fun`**: compila (`./bin/fun`), monta (`as --64`), liga (`ld`) e executa o programa gerado (com `timeout 20`), devolvendo o que ele imprimiu.
- **`check_valid arquivo valor`**: roda o programa pelo `run_asm` **e** pelo interpretador (`--eval`) e exige que **os dois deem exatamente o valor esperado**. Se o assembly errar, o interpretador errar ou os dois discordarem, falha. É o teste principal.
- **`check_invalid arquivo categoria`**: o compilador tem que **rejeitar** o programa com código de saída 1 e uma mensagem que comece com `Erro lexico`, `Erro sintatico` ou `Erro semantico` — a categoria certa, não qualquer erro.
- **`check_limite arquivo`** (projeto final): compila, monta e executa; o programa e o interpretador têm que **terminar com código 2** e escrever "fora dos limites" em stderr.
- **`check_tree_eq a.fun b.fun`** (atividade 10): o `--tree` dos dois programas tem que ser **idêntico**.

## 9.2 Programas de valor (atividade 9, a base)

Cada arquivo é um programa pequeno com o resultado esperado conferido à mão. Todos passam por assembly e interpretador.

| Arquivo | Esperado | O que testa |
|---|---|---|
| `fun_minimo` | 42 | Menor programa: `main { return 7 * 6; }` |
| `fun_menor_inteiro` | -9223372036854775808 | Estouro até o menor inteiro de 64 bits: confere que `imprime_num` o imprime certo |
| `fun_abs` | 1705 | Função com `if/else`; `abs(-17)*100 + abs(5)` |
| `fun_fib` | 89 | Fibonacci recursivo (`fib(10)`) |
| `fun_locais_pdf` | 131714583 | Exemplo `f(x)` com locais, do enunciado da atividade 9 (confere deslocamentos de parâmetro e locais) |
| `fun_ordem_params` | 10798 | `f(11, 202)` com `x*1000 - y`: parâmetros na ordem certa |
| `fun_sem_params` | 20 | Função sem parâmetros usando uma global |
| `fun_sem_locais` | 321 | Função só com parâmetros |
| `fun_so_retorno` | 5 | Função que só tem `return` |
| `fun_muitos_params` | 204 | 8 parâmetros: confere os deslocamentos de todos |
| `fun_cadeia` | 168 | `f` chama `g` que chama `h` |
| `fun_args_chamadas` | 1214 | Chamadas aninhadas nos argumentos |
| `fun_chamada_cond` | 90 | Chamada dentro de `if` e de `while` |
| `fun_while_func` | 1015015 | Chamada na condição de `while` |
| `fun_init_global_local` | 491260 | Inicializadores de globais e locais que chamam funções |
| `fun_recursao_local_cmds` | 3025 | Recursão e laços com locais (`sp(10)` = soma de cubos) |
| `fun_fatorial` | 1307674368000 | `fat(15)` (números grandes, 64 bits) |
| `fun_mdc` | 21006 | Euclides recursivo |
| `fun_ackermann` | 961 | Recursão muito funda e ramificada |
| `fun_recursao_profunda` | 4501500 | `soma(3000)`: 3000 quadros de pilha |
| `fun_esconde_global` | 60100900 | Parâmetro/local escondem global de mesmo nome |
| `fun_altera_global` | 707 | Função muda uma global; efeito visível depois |
| `fun_nomes_runtime` | 1302 | Nomes de variável/função/parâmetro iguais a rótulos do runtime (`buffer`, `sair`, `Lfim0`...) sem colisão: prova dos prefixos `var_`/`fun_` |
| `fun_ordem_avaliacao` | 32423022 | **Ordem de avaliação**: argumentos da direita para a esquerda (`pair(mark(1),mark(2),mark(3))` dá `321,32,3`), `<` avalia o direito antes (`mark(4) < mark(5)` compara `54 < 5`), `+` da esquerda para a direita (dá `22`) |

**Programas inválidos da atividade 9** (todos checados por categoria):

- **Léxico** (1): caractere inesperado.
- **Sintáticos** (19): declaração sem `var`, sem `main`, `main` sem chaves, `var` dentro do `main`, função sem chaves/parênteses/`return`, função aninhada, `return` dentro de `if`, `var` depois de comando, vírgula sobrando (parâmetros e argumentos) ou dupla, parâmetro que não é identificador, chamada sem `)`, palavra reservada como nome de variável/parâmetro, chamada usada como comando, lixo depois do `main`.
- **Semânticos** (26): função/variável/argumento não declarados, uso antes da declaração, aridade a menos/a mais/zero, chamar variável (global e local), usar função como variável, atribuir a função, **recursão mútua**, redeclaração (função, global, `var` com nome de função, parâmetro repetido, local repetida, local igual a parâmetro), uso de local fora da função/de outra função, parâmetro fora da função, local usada antes da declaração, global usada antes, global/local que usa a si mesma no inicializador, atribuição a local alheia no `main`.

**Programas grandes gerados (atividade 9):**

- Expressão com 3000 parênteses aninhados à esquerda e à direita (`1 + 1 + ... = 3001`): testa profundidade do parser e do gerador.
- 500 funções encadeadas (`f499(0) = 500`) e 500 chamadas aninhadas.
- Função com 100 variáveis locais; função com 50 parâmetros (soma ponderada = 42925).
- **Recursão com 100000 níveis** (`5000050000`): testa a pilha do assembly e o `ensure_big_stack` do interpretador.
- **40 programas aleatórios** (gerados por `awk` com a semente como parâmetro): funções com 0 a 3 parâmetros, locais, chamadas a funções anteriores, alteração de globais, `if` e `while`. O valor esperado é o do interpretador, e o assembly tem que dar o mesmo.

## 9.3 Testes da atividade 10 (açúcar sintático)

**Valores** (`fun_sugar_*`, 14 programas), um por tópico:

| Arquivo | Esperado | O que testa |
|---|---|---|
| `compostas` | 201809 | `+= -= *= /=` em globais, locais, parâmetros; `x *= y + 7` ≠ `x = x*y + 7` |
| `menor_igual` | 1011110011 | `<=` e `>=` nos três casos (menor, igual, maior) |
| `efeito_unica_vez` | 83 | **Cada operando de `<=`/`>=` é avaliado uma única vez** (conta chamadas a `tick`) e `&&`/`||` avaliam os dois lados |
| `incdec` | 1003029 | `++`/`--` em global/local/parâmetro/laços |
| `negacao` | -93975810 | `-x`, `- -x`, `-(a+b)`, `2 * -3`, `-f(3)`, `a - -b` |
| `if_sem_else` | 11111203 | `if` sem `else` aninhado e em sequência |
| `var_sem_init` | 1707 | `var x;` em global e local vale 0 |
| `logicos` | 18360 | Tabela-verdade de `&& || !` com operandos 2, 5, -1 |
| `logicos_prec` | 253 | Precedência: `a || b && c`, `!a && b` |
| `logicos_cond` | 103718 | `&&`/`||` dentro de `if` e `while` |
| `for` | 1248055 | `for` simples, aninhado, zero iterações, passos `++`, `+=`, `-=` |
| `for_cond_chamada` | 2006 | Condição do `for` com chamada de função (reavaliada a cada volta) |
| `primos` | 25 | Primos até 100 com `for` e `&&` |
| `fatorial_mdc` | 36288000021 | Fatorial iterativo e mdc com `for` |

**Forma da árvore** (`fun_arvore_*`, 8 pares): `check_tree_eq` compara o `--tree` do programa com açúcar com o do programa equivalente escrito à mão no núcleo (`.core.fun`): `compostas`, `incdec`, `comparacao`, `negacao`, `logicos`, `if_sem_else`, `var_sem_init`, `for`. Se as duas árvores saem idênticas, a transformação é **exatamente** a documentada.

**Inválidos** (35): léxicos (`&` e `|` sozinhos), sintáticos (`x +=;`, `x++` sem `;`, `y = x++;`, `1 + x++`, `5++;`, `for` com parte faltando/sem chaves/com `var`/`;` sobrando/condição vazia/sem parênteses, `x =< y`, `<=` incompleto, `!` sem operando, `var ;`, `var 3;`, `for` usado como nome, `else` sem `if`) e semânticos (alvo de `+=`/`++` não declarado ou função, variável não declarada no cabeçalho ou corpo do `for`, na negação, em `&&`/`||`, local sem inicializador usada antes de declarada).

**Programas grandes gerados (atividade 10):** 3001 negações aninhadas (`- - - ... 7 = -7`); 2000 `x++` + 500 `x--` + 500 `x += 2` = 2500; **20 `for` aninhados** de 2 iterações (`2^20 = 1048576`); 600 `&&` encadeados (=1) e 600 `||` (=1); 300 `if` sem `else` em sequência (=300).

**40 pares aleatórios** (`tests/gen_par.awk`): para cada semente, o `awk` escreve **dois programas equivalentes**: um com açúcar sintático e outro só com a linguagem núcleo, usando as fórmulas do enunciado onde elas valem (`(A<B)+(A==B)`, `1 - A` para 0/1...). O resultado dos **dois**, no assembly e no interpretador, tem que ser igual. É um **oráculo independente do desaçucaramento**: se a transformação tivesse um erro, os dois programas divergiriam.

## 9.4 Testes do projeto final (arrays)

**Valores** (`fun_arr_*`, 15 programas; valores esperados calculados em Python):

| Arquivo | Esperado | O que testa |
|---|---|---|
| `basico` | 285081 | Array global: preenche com `i*i` e soma |
| `local` | 36108 | Array local de função; cada chamada tem o seu |
| `zerado` | 750 | Arrays começam em 0; um array local **volta a ser zerado** a cada chamada (a 1ª chamada escreve 5, a 2ª tem que ler 0 de novo) |
| `recursao` | 165 | Cada ativação recursiva tem o seu array local (10 níveis) |
| `crivo` | 168 | Crivo de Eratóstenes, primos abaixo de 1000 |
| `bubble` | 550730 | Bubble sort de 40 números pseudo-aleatórios; soma ponderada pelo índice (se a ordenação errar, o resultado muda) |
| `fib_memo` | 2880067194370816120 | Tabela de Fibonacci até 90 (valor perto do limite de 64 bits) |
| `indice_array` | 104523 | O índice é um elemento de outro array: `p[p[p[i]]]` |
| `sombra` | 305013 | Array local esconde array global e escalar global de mesmo nome |
| `param_apos_locais` | 99457 | Escalares e arrays locais intercalados, dois parâmetros: confere o layout do quadro |
| `ordem` | 10000110 | `a[idx()] = val()`: o índice é calculado antes do valor |
| `acucar` | 1202 | Arrays com `<=`, `>=`, `!`, `||`, `&&`, `-` (extensões da atividade 10) |
| `tam1` | 48 | Arrays de tamanho 1 (global e local) |
| `matriz` | 3825 | Produto de matrizes 3×3 em arrays lineares |
| `ultimo` | 691 | O último elemento (índice N-1) é acessível; local e global |

**Erros de limites em tempo de execução** (`fun_arr_erro_*`, 8 programas, `check_limite`): índice igual ao tamanho na leitura e na escrita; índice **negativo** vindo de variável (leitura e escrita); índice fora em array **local**; índice fora em função **recursiva funda**; índice **calculado** (`a[i*i+1]`); **escrita com índice inválido e valor com efeito colateral** (o programa tem que falhar antes de executar o efeito). O assembly e o interpretador têm que terminar com **código 2**.

**Erros de compilação** (`fun_invalid_arr_*`, 43 programas):

- **Sintáticos** (16): `a[0] += 1`, `a[0]++`, `var a[3] = 1;`, tamanho não literal (`var a[n];`), `var a[];`, `var a[-3];`, `var a[3;`, falta `;`, `a[]`, `a[1;`, `a[1]]`, `]` sozinho, `a[0] =;`, `a[0];`, parâmetro de função como array, `var` depois de comando.
- **Semânticos** (27): índice constante fora (`a[5]`, `a[-1]`, escrita `a[3] = 1`), tamanho zero ou maior que 100000 (global e local), escalar indexado (leitura e escrita), parâmetro indexado, array sem índice, atribuição a array, array como argumento, array/índice não declarado, função indexada, redeclaração (array/array, escalar/array, local, local × parâmetro), `a++`/`a += 1` em array, índice que é array, array local usado fora da função ou antes da declaração, array não declarado dentro de `for`.

**Arrays grandes** (gerados): global de **100000 elementos** (soma = 4999950000); local de **50000 elementos** em função chamada duas vezes (4999900000); **200 arrays globais e 60 locais** ao mesmo tempo (soma dos valores = 21670).

**40 programas aleatórios com arrays** (`tests/gen_arr.awk`): arrays `A[8]`, `B[6]`, `P[8]`, array local `L[4]` numa função; índices **sempre válidos** (constantes, o contador de um `for` de 0 a 7 em arrays de tamanho 8, ou `P[...]`, cujos valores são 0 a 3); `if`, `for` e atribuições a elementos; o valor do assembly tem que bater com o do interpretador.

## 9.5 Contagem

| Grupo | Verificações |
|---|---|
| Atividade 9 (base: valores, inválidos, grandes, 40 aleatórios) | 117 |
| Atividade 10 (açúcar: valores, árvores, inválidos, grandes, 40 pares ×2) | 143 |
| Projeto final (arrays: valores, limites, inválidos, grandes, 40 aleatórios) | 109 |
| **Total** | **369** |

## 9.6 Validações extras feitas fora do script

- **Teste de mutação:** de propósito, estragamos o compilador de 7 jeitos (tirar o `jge`; tirar o `jl`; não zerar o array local; contar 1 posição por array no quadro; avaliar o valor antes do índice no interpretador; deslocar o limite em 1; aceitar índice constante igual ao tamanho) e rodamos a suíte. **Todas as mutações foram detectadas** (de 1 a 43 testes falham em cada). Na atividade 10 foram 9 mutações do desaçucaramento (trocar `<=` por `>=`, `||` por `&&`, `x -= e` por `e - x`, etc.), todas detectadas. Isso prova que os testes realmente testam.
- **Sanitizers:** compilamos o compilador com `-fsanitize=address,undefined` e rodamos todos os programas de arrays (válidos e inválidos, em `--eval`, `--tree`, `--tokens` e `--asm`): nenhum problema de memória nem comportamento indefinido.
- **Estresse:** 600 sementes extras do gerador de arrays (além das 40 do script), comparando assembly e interpretador: nenhuma divergência.
- **Cópias idênticas:** `diff -r` entre `compiler/` e `projeto-final/` (e antes `atv10/`) para `src/`, `include/` e `tests/`.
- **Build limpo:** `make clean && make` sem nenhum warning com `-Wall -Wextra`.

## 9.7 Por que esses testes convencem

1. **Duas implementações independentes** (interpretador e assembly) têm que concordar;
2. os valores esperados foram **calculados fora do compilador** (Python, à mão);
3. há testes de **fronteira** (último índice, índice igual ao tamanho, zero iterações, tamanho 1);
4. há testes de **erro** com a categoria certa;
5. há testes de **escala** (arrays de 100 mil, 3000 níveis de parênteses, 100 mil níveis de recursão);
6. há **geração aleatória** com sementes fixas (reprodutível);
7. a **mutação** mostra que, se o código quebrar, algum teste falha.

---

# 10. Como escrever programas em Fun (para decorar e mostrar)

Todos os programas desta seção estão em arquivos prontos na pasta [`docs/exemplos/`](exemplos), com os resultados já conferidos (assembly e interpretador deram o mesmo valor, e os números foram confirmados por conta própria). Para ensaiar, rode-os na ordem.

## 10.1 Checklist de um programa válido

1. **Primeiro** as declarações globais (`var` e `fun`), **depois** `main`. Nada fora disso.
2. Uma `fun` só chama funções **declaradas acima dela** (ou ela mesma, para recursão).
3. Dentro de uma `fun`: **primeiro** todas as `var` locais (e arrays), **depois** os comandos, e **por último** `return expressao;` — exatamente um, no fim.
4. O `main` **não declara variáveis** (use globais) e termina também com `return expressao;`. Esse valor é impresso.
5. **Todo bloco leva chaves** (`if`, `else`, `while`, `for`), mesmo com um comando só.
6. **Toda declaração e todo comando termina com `;`**; blocos (`}`) não.
7. Condição de `if`/`while`/`for` **sem parênteses obrigatórios**: `if a > b { ... }`. (No `for` os parênteses do cabeçalho são obrigatórios.)
8. Nomes: **letras e dígitos**, começando por letra, **sem `_`**.
9. **Não existem**: comentários, `else if`, `!=`, `%`, `print`, strings, `return` dentro de `if`/`while`/`for`.
10. **Não declare** a mesma variável duas vezes no mesmo escopo; **declare antes de usar**.
11. Arrays: `var nome[N];` com N literal de 1 a 100000; **sempre com índice** (`nome[i]`); só atribuição simples em elemento (`a[i] = ...`).
12. Para trocar o sinal: `-x`; dois seguidos precisam de espaço: `- -x` (`--` é decremento).

## 10.2 Regras para devolver um valor com um `if`

Como não existe `return` dentro do `if`, o padrão é guardar o resultado numa variável local e retorná-la no fim:

```
fun maximo(a, b) {
  var r = b;
  if a > b {
    r = a;
  }
  return r;
}
```

## 10.3 Os exemplos (rode nesta ordem)

Convenção: o resultado de `main` é o que o programa imprime. "Esperado" é o valor impresso.

**01 — o menor programa** (`01_minimo.fun`) → `42`

```
main {
  return 7 * 6;
}
```

**02 — precedência** (`02_precedencia.fun`) → `4`

```
var a = 2;
var b = 3;
main {
  return a + b * 4 - (a + b) * 2;
}
```

`2 + 12 - 10 = 4`. `*` antes de `+`/`-`; parênteses mudam a ordem.

**03 — funções com parâmetros e locais** (`03_funcao.fun`) → `330`

```
fun dobro(x) {
  return x * 2;
}
fun soma3(a, b, c) {
  var t = a + b;
  return t + c;
}
main {
  return soma3(dobro(5), 20, 300);
}
```

`dobro(5) = 10`; `soma3(10, 20, 300) = 330`.

**04 — `if`/`else` e negação** (`04_if_else.fun`) → `4208`

```
fun maximo(a, b) {
  var r = b;
  if a > b {
    r = a;
  }
  return r;
}
fun abs(x) {
  var r = x;
  if x < 0 {
    r = -x;
  } else {
    r = x;
  }
  return r;
}
main {
  return maximo(17, 42) * 100 + abs(-8);
}
```

`maximo(17,42) = 42`, `abs(-8) = 8`: `4200 + 8`. Mostra o `if` sem `else` (açúcar) e a negação unária `-x`.

**05 — `while` e `+=`/`++`** (`05_while.fun`) → `55`

```
var i = 1;
var soma = 0;
main {
  while i <= 10 {
    soma += i;
    i++;
  }
  return soma;
}
```

**06 — `for`** (`06_for.fun`) → `1140`

```
var i;
var soma;
main {
  for (i = 0; i < 20; i += 2) {
    soma += i * i;
  }
  return soma;
}
```

`var i;` e `var soma;` valem 0 (açúcar). Soma dos quadrados dos pares menores que 20.

**07 — recursão** (`07_recursao.fun`) → `362880055`

```
fun fat(n) {
  var r = 1;
  if n > 1 {
    r = n * fat(n - 1);
  }
  return r;
}
fun fib(n) {
  var r = n;
  if n > 1 {
    r = fib(n - 1) + fib(n - 2);
  }
  return r;
}
main {
  return fat(10) * 100 + fib(10);
}
```

`10! = 3628800`, `fib(10) = 55`: `362880000 + 55`. Bom para mostrar o quadro de pilha.

**08 — operadores lógicos e `for` com função** (`08_logicos.fun`) → `15`

```
fun primo(n) {
  var d;
  var r = 1;
  if n < 2 { r = 0; }
  for (d = 2; d * d <= n && r; d++) {
    if n - n / d * d == 0 { r = 0; }
  }
  return r;
}
var n;
var cont;
main {
  for (n = 1; n <= 50; n++) {
    cont += primo(n);
  }
  return cont;
}
```

Conta os primos até 50 (são 15). Usa `<=`, `&&`, `for`, `++`, `+=`, `var x;`. O resto da divisão é `n - n / d * d` (não existe `%`).

**09 — array global** (`09_array_basico.fun`) → `285`

```
var v[10];
var i;
var soma;
main {
  for (i = 0; i < 10; i++) {
    v[i] = i * i;
  }
  for (i = 0; i < 10; i++) {
    soma += v[i];
  }
  return soma;
}
```

**10 — máximo de um array** (`10_array_maximo.fun`) → `91`

```
var v[8];
var i;
var maior;
main {
  v[0] = 14; v[1] = 3; v[2] = 91; v[3] = 27;
  v[4] = 58; v[5] = 6;  v[6] = 73; v[7] = 40;
  maior = v[0];
  for (i = 1; i < 8; i++) {
    if v[i] > maior {
      maior = v[i];
    }
  }
  return maior;
}
```

**11 — array local numa função** (`11_array_local.fun`) → `55090`

```
fun somaquadrados(n) {
  var t[5];
  var i;
  var s;
  for (i = 0; i < 5; i++) {
    t[i] = (n + i) * (n + i);
  }
  for (i = 0; i < 5; i++) {
    s += t[i];
  }
  return s;
}
main {
  return somaquadrados(1) * 1000 + somaquadrados(2);
}
```

`1+4+9+16+25 = 55` e `4+9+16+25+36 = 90`: `55000 + 90`. Cada chamada tem o seu array, zerado na entrada.

**12 — crivo de Eratóstenes** (`12_crivo.fun`) → `25`

```
var composto[100];
var i;
var j;
var primos;
main {
  for (i = 2; i < 100; i++) {
    if composto[i] == 0 {
      primos++;
      for (j = i * i; j < 100; j += i) {
        composto[j] = 1;
      }
    }
  }
  return primos;
}
```

São 25 primos abaixo de 100. Exemplo mais convincente de "para que servem os arrays".

**13 — ordenação (bubble sort)** (`13_ordenacao.fun`) → `123579`

```
var v[6];
var i;
var j;
var t;
var r;
main {
  v[0] = 5; v[1] = 2; v[2] = 9; v[3] = 1; v[4] = 7; v[5] = 3;
  for (i = 0; i < 5; i++) {
    for (j = 0; j < 5 - i; j++) {
      if v[j] > v[j + 1] {
        t = v[j];
        v[j] = v[j + 1];
        v[j + 1] = t;
      }
    }
  }
  for (i = 0; i < 6; i++) {
    r = r * 10 + v[i];
  }
  return r;
}
```

O vetor `5 2 9 1 7 3` ordenado é `1 2 3 5 7 9`; o laço final o compõe no número `123579`. Como a linguagem não tem `print`, "mostrar" um array é compô-lo num número.

**14 — Fibonacci com tabela** (`14_fibonacci_tabela.fun`) → `7778742049`

```
var f[50];
var i;
main {
  f[1] = 1;
  for (i = 2; i < 50; i++) {
    f[i] = f[i - 1] + f[i - 2];
  }
  return f[49];
}
```

`fib(49) = 7778742049` (maior que 32 bits: mostra os inteiros de 64 bits).

**15 — matriz 2×2 em array linear** (`15_matriz.fun`) → `19224350`

```
var a[4];
var b[4];
var c[4];
var i;
var j;
var k;
main {
  a[0] = 1; a[1] = 2; a[2] = 3; a[3] = 4;
  b[0] = 5; b[1] = 6; b[2] = 7; b[3] = 8;
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      for (k = 0; k < 2; k++) {
        c[i * 2 + j] = c[i * 2 + j] + a[i * 2 + k] * b[k * 2 + j];
      }
    }
  }
  return c[0] * 1000000 + c[1] * 10000 + c[2] * 100 + c[3];
}
```

`[[1,2],[3,4]] × [[5,6],[7,8]] = [[19,22],[43,50]]`, compostos em `19224350`. A posição `(linha, coluna)` é o índice `linha*2 + coluna`.

**16 — erro de limites** (`16_erro_limites.fun`) → mensagem e **código de saída 2**

```
var v[5];
var i = 5;
main {
  v[0] = 1;
  return v[i];
}
```

`./bin/fun --eval` imprime `Erro de execucao: indice 5 fora dos limites do array 'v' (tamanho 5)`; o programa compilado imprime `Erro de execucao: indice de array fora dos limites`. Os dois terminam com código 2 (confira com `echo $?` logo depois). Mostre também a versão com `v[5]` direto (índice constante): é **erro de compilação**, não de execução.

## 10.4 Erros que o compilador reporta (mensagens reais)

A posição é o deslocamento em caracteres (começa em 0) do ponto do erro no arquivo.

| Código | Mensagem |
|---|---|
| `main { return 5 $ 2; }` | `Erro lexico na posicao 16: caractere inesperado '$'` |
| `main { return 1 + ; }` | `Erro sintatico na posicao 18: esperava um numero, identificador ou '(', encontrado ';'` |
| `var x = 1; main { x = 2 return x; }` | `Erro sintatico na posicao 24: esperava ';' apos a atribuicao` |
| `main { var y = 1; return y; }` | `Erro sintatico na posicao 7: esperava 'return' com a expressao de resultado` |
| `fun f(a) { if a { return 1; } return 2; } ...` | `Erro sintatico ...: 'return' nao e um comando: so pode aparecer no fim do programa` |
| `fun f() { var a = 1; a = 2; var b = 3; ...` | `Erro sintatico ...: declaracoes 'var' devem vir antes dos comandos` |
| `main { return 1 != 2; }` | `Erro sintatico na posicao 16: esperava ';' ...` (`!=` não existe) |
| `var v[3]; main { v[0] += 1; ... }` | `Erro sintatico ...: esperava '=' apos o elemento do array (so atribuicao simples e permitida)` |
| `main { return y; }` | `Erro semantico na posicao 14: variavel 'y' nao foi declarada` |
| `fun f(a) {...} main { return f(1, 2); }` | `Erro semantico ...: funcao 'f' espera 1 argumento(s), recebeu 2` |
| `fun par(n) { return impar(n); } fun impar...` | `Erro semantico ...: funcao 'impar' nao foi declarada` (sem recursão mútua) |
| `var v[3]; main { return v; }` | `Erro semantico ...: array 'v' precisa de indice: v[i]` |
| `var v[3]; main { v[3] = 1; ... }` | `Erro semantico ...: indice 3 fora dos limites do array 'v' (tamanho 3)` |
| `var v[0]; ...` | `Erro semantico ...: tamanho do array 'v' deve estar entre 1 e 100000` |

## 10.5 Programa de "tudo junto" para uma última demonstração

Use `tests/fun_arr_acucar.fun` (arrays com `<=`, `>=`, `!`, `||`, `&&`, negação e `for`, retorna `1202`) para mostrar que arrays e açúcar sintático convivem. Rode `--tree` e aponte como cada açúcar virou núcleo.

---

# 11. Como compilar, executar e depurar; roteiro da demonstração ao vivo

## 11.1 Pré-requisitos

Linux x86-64 com `g++` (C++17), `make`, e as ferramentas de montagem `as` e `ld` (pacote `binutils`). Para os testes, também `awk`, `timeout` e `sh`.

## 11.2 Comandos

Sempre a partir da pasta do projeto (`projeto-final/` ou `compiler/`), pois o `.s` inclui `x86-64-linux/runtime.s` com **caminho relativo**.

```sh
cd projeto-final

make                                  # gera bin/fun
make clean                            # remove bin/ e obj/

./bin/fun programa.fun                # gera asm/programa.s   (equivale a --asm)
./bin/fun --tokens programa.fun       # lista os tokens
./bin/fun --tree programa.fun         # árvore depois do desaçucaramento
./bin/fun --eval programa.fun         # interpretador: imprime o valor
./bin/fun --tokens --tree --eval programa.fun   # opções combinam

as --64 -o asm/programa.o asm/programa.s   # monta
ld -o asm/programa asm/programa.o          # liga
./asm/programa                              # executa e imprime o valor
echo $?                                     # código de saída (0; 2 em erro de limites)
```

**Função de ajuda** para a demonstração (cole no terminal uma vez):

```sh
roda() { ./bin/fun "$1" >/dev/null && n=$(basename "$1" .fun) \
  && as --64 -o asm/$n.o asm/$n.s && ld -o asm/$n asm/$n.o && ./asm/$n; }
# uso:  roda ../docs/exemplos/12_crivo.fun
```

**Testes:**

```sh
make && ./tests/run_fun_tests.sh        # roda tudo; termina com "Todos os testes passaram."
./tests/run_fun_tests.sh | grep -c ok   # quantas verificações passaram (369)
./tests/run_fun_tests.sh | grep FAIL    # deve ficar vazio
```

O script cria `asm/` com os `.s`, `.o`, executáveis e os programas gerados; essa pasta é ignorada pelo git.

## 11.3 Roteiro da demonstração (cerca de 5 minutos)

**Passo 0 — preparação** (antes de apresentar): `cd projeto-final && make clean && make`, cole a função `roda`, deixe o terminal com fonte grande, deixe um editor com `09_array_basico.fun` aberto.

**Passo 1 — compilar o compilador** (10 s): `make` — mostrar que compila sem avisos.

**Passo 2 — um programa de ponta a ponta** (1 min), `09_array_basico.fun`:
1. Mostrar o fonte (poucas linhas).
2. `./bin/fun --tokens ../docs/exemplos/09_array_basico.fun | head` — "o léxico: texto vira tokens, com a posição".
3. `./bin/fun --tree ../docs/exemplos/09_array_basico.fun` — "a árvore depois do desaçucaramento: o `for` virou `while`, o `i++` virou `i = i + 1`; os arrays continuam como `v[i]`".
4. `./bin/fun --eval ../docs/exemplos/09_array_basico.fun` — "o interpretador dá 285".
5. `./bin/fun ../docs/exemplos/09_array_basico.fun` e `sed -n 1,40p asm/09_array_basico.s` — "o assembly: a verificação de limites e o acesso indexado".
6. `roda ../docs/exemplos/09_array_basico.fun` — "o executável dá 285: igual ao interpretador".

**Passo 3 — o que o projeto final acrescentou** (1 min): `roda ../docs/exemplos/12_crivo.fun` (25), depois `roda ../docs/exemplos/13_ordenacao.fun` (`123579`). Mostrar um array local (`11_array_local.fun`, `55090`) e abrir o `.s` para o `rep stosq`.

**Passo 4 — erros** (1 min):
1. `./bin/fun ../docs/exemplos/16_erro_limites.fun --eval; echo $?` → mensagem e `2`.
2. `roda ../docs/exemplos/16_erro_limites.fun; echo $?` → mensagem e `2`.
3. Editar para `v[5]` (índice constante) e compilar: **erro semântico** em tempo de compilação.
4. Mostrar um erro sintático (retirar um `;`) e um semântico (usar variável não declarada).

**Passo 5 — extensões da atividade 10 e açúcar** (1 min): `./bin/fun --tree tests/fun_arvore_for.fun` e depois o `.core.fun` equivalente: mesma árvore. "É assim que testamos que o desaçucaramento está exato."

**Passo 6 — testes** (30 s): `./tests/run_fun_tests.sh | tail -3` → `Todos os testes passaram.`; mencionar 369 verificações, o interpretador como oráculo e os testes de mutação.

**Plano B se algo falhar ao vivo:** tenha estes comandos já executados num segundo terminal (ou capturas de tela): `make`, `--tree` do crivo, o `.s` do `09`, o resultado dos testes. Se `as`/`ld` não estiverem no computador da apresentação, mostre o `--eval` e o `.s` (a geração de código funciona sem `as`).

---

# 12. Perguntas que o professor pode fazer, com respostas

**Gerais**

1. **O que é desaçucaramento e por que é feito depois da semântica?** É reescrever a árvore trocando construções "açucaradas" por equivalentes do núcleo. É depois da semântica porque assim erros apontam para o que o programador escreveu e porque só precisamos transformar programas já válidos; e é antes do código para que o gerador não precise conhecer as extensões.
2. **Qual a diferença entre açúcar sintático e uma extensão "de verdade"?** O açúcar não adiciona poder à linguagem nem exige geração de código nova (tudo se reescreve no que já existe). Arrays exigiram memória indexada, espaço de tamanho variável no quadro e verificação de limites, então não são açúcar.
3. **Por que o interpretador, se já há o gerador?** Para depurar sem montar, e como segunda implementação independente: os testes comparam as duas.
4. **O que é uma gramática sem recursão à esquerda e por que importa?** Uma regra do tipo `exp ::= exp '+' termo` faria uma descida recursiva entrar em laço infinito. Escrevemos `exp ::= termo ('+' termo)*` e o laço produz a associatividade à esquerda.
5. **Como a precedência é implementada?** Uma função por nível; cada uma chama a de nível imediatamente maior; o nível mais fundo é o de maior precedência (`un`/`prim`).

**Léxico e sintaxe**

6. **O que é *maximal munch*?** Sempre aceitar o token mais longo possível: `<=` é um token, não `<` mais `=`.
7. **Por que as chaves são obrigatórias?** Elimina a ambiguidade do `else` pendente.
8. **Por que `var` precisa vir antes dos comandos?** Simplifica o quadro da função: o número de posições locais é conhecido de antemão (`L`), o que fixa os deslocamentos dos parâmetros.
9. **Por que `return` só no fim?** Só existe um ponto de saída por função: o gerador não precisa de saltos para o epílogo. (Permitir `return` em qualquer ponto era uma das extensões simples sugeridas.)
10. **Como o parser reporta a posição do erro?** Cada token guarda sua posição (deslocamento em caracteres); a mensagem usa a do token em que a análise falhou, ou o fim do arquivo.

**Semântica**

11. **O que a análise semântica verifica?** Declaração antes do uso, tipo de entidade (variável/função/array), aridade, redeclaração, regras de arrays (índice constante, tamanho, uso sempre com índice).
12. **Como a recursão direta é aceita mas a mútua não?** A função entra na tabela **antes** de o corpo ser analisado; uma função declarada depois ainda não está na tabela.
13. **Como funciona o escopo?** Duas tabelas: local (parâmetros e locais da função atual) na frente da global; local esconde global. Uma local só é visível depois do próprio inicializador.
14. **Por que a semântica roda antes do `desugar`?** Para as mensagens falarem do código original (`x +=`), e porque as regras são mais simples sobre a forma original.

**Geração de código**

15. **Como funciona o esquema de pilha?** O resultado de cada expressão fica em `%rax`; para operações binárias, o operando esquerdo é guardado na pilha enquanto o direito é calculado; nenhum registrador é preservado entre subexpressões, então chamadas de função podem aparecer em qualquer lugar.
16. **Como é o quadro de uma função?** `push %rbp; sub $8L,%rsp; mov %rsp,%rbp`: local `i` em `8*i(%rbp)`, parâmetro `j` em `8*L+16+8*j(%rbp)`. Quem chama empilha os argumentos do último ao primeiro e os remove depois do `call`.
17. **Por que os argumentos são empilhados da direita para a esquerda?** Para que o parâmetro 0 fique no menor endereço (logo acima do endereço de retorno), com deslocamento fixo sem depender do número de argumentos.
18. **Como a recursão não sobrescreve variáveis?** Cada chamada cria um quadro novo na pilha.
19. **Como `<` produz 0 ou 1?** `cmp` ajusta as flags; `setl %cl` grava 1 ou 0 em `%cl` (com `%rcx` zerado antes); o valor vai para `%rax`.
20. **Como a divisão é feita?** `cqo` estende o sinal de `%rax` para `%rdx` e `idiv %rbx` divide `%rdx:%rax` por `%rbx`; o quociente fica em `%rax`.
21. **Como o resultado é impresso sem `printf`?** A rotina `imprime_num` converte o número em decimal num buffer (de trás para frente) e usa a chamada de sistema `write` (número 1) no descritor 1.
22. **Para que servem os prefixos `fun_` e `var_`?** Para que nomes de programa não colidam com rótulos do runtime/gerador (`buffer`, `sair`, `Lfim0`).

**Arrays**

23. **Por que arrays?** Complexidade média, atravessa todas as etapas, fácil de demonstrar e é o que mais usa a máquina (memória indexada).
24. **Como um array global é guardado?** `.lcomm var_a, 8*N` na seção `.bss`, que o sistema entrega zerada.
25. **E um array local?** `N` posições seguidas do quadro da função, zeradas na entrada com `rep stosq`. Isso muda o cálculo de `L` e, por isso, os deslocamentos dos parâmetros (`8*L+16+8*j`).
26. **Como é feito `a[i]`?** Calcula o índice em `%rax`, verifica `0 <= i < N` (`cmp`/`jl`/`cmp`/`jge`), e acessa `base(,%rax,8)`; o hardware multiplica o índice por 8.
27. **O que acontece com índice inválido?** Em tempo de execução: mensagem no stderr e código de saída 2, no assembly e no interpretador. Se o índice é constante, o compilador rejeita o programa.
28. **Por que verificar limites?** Previsibilidade: em C, escrever fora de um array é comportamento indefinido; aqui o erro é detectado e idêntico no interpretador e no assembly.
29. **Por que `a[i] += 1` não existe?** Desaçucarar para `a[i] = a[i] + 1` repete o índice, que pode ter efeito colateral (`a[f()] += 1` chamaria `f` duas vezes). Fazer certo exigiria clonar a árvore ou uma variável temporária; ficou como trabalho futuro.
30. **Por que não dá para passar array como argumento?** Exigiria parâmetro por referência (endereço) e um mínimo de tipos nas chamadas. Arrays globais já são acessíveis em qualquer função; é a primeira extensão futura.
31. **Qual o custo da verificação de limites?** Quatro instruções por acesso (`cmp`, `jl`, `cmp`, `jge`); é o preço de detectar o erro.
32. **Como garantiram que está certo?** Valores esperados calculados em Python, 40 programas aleatórios comparando assembly e interpretador, 600 sementes extras, mutação (sete defeitos injetados, todos detectados), AddressSanitizer/UBSan.

**Testes e processo**

33. **Como funciona o teste de valor?** O programa passa pelo assembly e pelo interpretador; as duas saídas têm que ser iguais ao valor esperado, calculado por fora.
34. **E os de erro?** O compilador tem que rejeitar com código 1 e mensagem da categoria certa (léxico, sintático ou semântico). Os de limites exigem código 2 nas duas formas de execução.
35. **O que é o teste de mutação?** Estragar o compilador de propósito (por exemplo, tirar o `jge`) e conferir que a suíte acusa. Se nenhum teste falhasse, os testes seriam fracos.
36. **O que cada integrante fez?** (Combinem a resposta antes: o repositório mostra autoria somente dos três alunos.)
37. **Como foi o uso de LLM?** O assistente Claude Code implementou o código, os testes e a documentação a partir dos enunciados e do código das atividades anteriores; o grupo revisou, testou e entende cada parte (por isso este roteiro).

**Limitações assumidas (diga você antes que perguntem)**

- **Pilha do programa compilado:** 8 MB por padrão. Recursão muito profunda (um milhão de níveis) ou muitos arrays locais grandes (por exemplo, `var a[1000]` numa função com 5000 níveis de recursão) terminam em *segmentation fault*, enquanto o `--eval` (que amplia a própria pilha) ainda funciona. `ulimit -s unlimited` no terminal contorna.
- Divisão por zero não é tratada (SIGFPE); sem recursão mútua; sem `return` no meio; sem strings/`print`; arrays de tamanho fixo e sem passagem como parâmetro; mensagem de limites do assembly sem o nome do array.

---

# 13. Cola de números e fatos

| Fato | Valor |
|---|---|
| Linguagens do projeto | C++17 (compilador), assembly x86-64 AT&T (saída), `awk`/`sh` (testes) |
| Binário / extensão | `bin/fun` / `.fun` |
| Opções | `--tokens --tree --eval --asm` (sem opção = `--asm`) |
| Códigos de saída | 0 ok; 1 erro de compilação/uso; 2 índice fora dos limites; 136 divisão por zero (SIGFPE) |
| Etapas | léxico → sintaxe → semântica → desaçucaramento → (árvore / interpretador / assembly) |
| Arquivos de código | `fun.cpp`, `fun_lexer`, `fun_parser`, `fun_semantic`, `fun_desugar`, `fun_codegen` (+ `fun_ast.hpp`) e `runtime.s` |
| Linhas (aprox.) | ~2000 de C++ (incluindo cabeçalhos), 79 de runtime |
| Açúcares (atividade 10) | `op=`, `++/--`, `<=`, `>=`, `-A`, `!A`, `&&`, `\|\|`, `if` sem `else`, `var x;`, `for` |
| Arrays | `var a[N];` N de 1 a 100000; `a[i]`; `a[i] = e;`; limites verificados; código 2 |
| Quadro de função | local `i`: `8*i(%rbp)`; parâmetro `j`: `8*L+16+8*j(%rbp)`; `L` = escalares + elementos de arrays |
| Rótulos | `fun_<nome>`, `var_<nome>`, `Lfalso<n>`, `Lfim<n>`, `Linicio<n>` |
| Verificação de índice | `cmp $0,%rax; jl erro_limite; cmp $N,%rax; jge erro_limite` |
| Testes | 369 verificações: 117 (base) + 143 (açúcar) + 109 (arrays) |
| Inválidos | 124 (46 base + 35 açúcar + 43 arrays) |
| Aleatórios | 40 (base) + 40 pares (açúcar) + 40 (arrays), mais 600 sementes de estresse |
| Mutação | 7 mutações em arrays (todas detectadas); 9 no açúcar (todas detectadas) |
| Grupo | Guilherme Urtiga Lopes Silva, João Bosco Duarte Filho, João Victor Oliveira Santos |
| Professor | Andrei Formiga |

**Cinco frases para guardar:**

1. "O compilador é um pipeline: léxico, sintaxe, semântica, desaçucaramento e geração de código, e todas as etapas trocam dados pela mesma árvore."
2. "O desaçucaramento reescreve a árvore, e por isso a atividade 10 não mexeu no gerador de código."
3. "Em tudo que a linguagem define, o interpretador e o assembly dão o mesmo resultado, e os testes exigem isso."
4. "Arrays foram a extensão do projeto final: atravessam todas as etapas, e o gerador ganhou memória indexada, espaço de tamanho variável no quadro e verificação de limites."
5. "Para cada coisa que implementamos há um teste que falharia se ela estivesse errada, e provamos isso quebrando o compilador de propósito."
