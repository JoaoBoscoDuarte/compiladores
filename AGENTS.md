# AGENTS.md

Guia para agentes de IA (e humanos) trabalhando neste repositório. É o
projeto da disciplina de Construção de Compiladores: um compilador em C++17
para x86-64/Linux, construído de forma incremental, uma atividade por vez
(EC1 → EC2 → EV → Cmd → Fun → Fun com açúcar sintático → Fun com arrays).

## Estrutura (leia antes de tocar em qualquer pasta)

- `compiler/` — **o compilador atual, sempre atualizado**. Reúne o estado
  mais recente de todas as atividades concluídas (hoje: linguagem Fun com
  açúcar sintático e arrays, binário `bin/fun`). É o que vale para entregas
  tipo "Marco" e a base das próximas atividades. Tem `README.md`/`Makefile`
  próprios — leia-os em vez de assumir.
- `atvN/` (`atv2` ... `atv10`) — **cópias autocontidas da entrega de cada
  atividade**, no estado em que foram submetidas (`README.md`, `Makefile`,
  `docs/<enunciado>.pdf`). São registro histórico: só edite uma `atvN/` já
  entregue para corrigir um erro real nela, nunca para adicionar
  funcionalidade.
- `projeto-final/` — entrega do Projeto Final (arrays de inteiros), autocontida
  como as `atvN/`; `compiler/` tem o mesmo código.
- `docs/` — material de apoio que **não** faz parte de nenhuma entrega
  (`ROTEIRO-APRESENTACAO.md`: roteiro da apresentação do projeto final;
  `exemplos/`: programas `.fun` de demonstração, todos conferidos).
- Raiz: `README.md` lista as pastas; `.gitignore` cobre os artefatos de build
  (`bin/`, `obj/`, `asm/`) de cada pasta e os `*.zip` — ao adicionar uma pasta
  de entrega nova, adicione as três linhas correspondentes lá.

## Fluxo ao terminar uma atividade nova

1. Crie a pasta `atvN/` como cópia autocontida de `compiler/` (sem
   `bin/ obj/ asm/`) e implemente a atividade nela, com o PDF do enunciado em
   `docs/` e um `README.md` sucinto com os 5 itens que o professor exige:
   como compilar, como executar, como rodar os testes, grupo, uso de LLM.
2. **Consolide em `compiler/`**: copie `include/`, `src/`, `tests/` e
   `x86-64-linux/`, atualize o `Makefile` (novo `.o` na lista) e o
   `README.md`. Confirme com `diff -r` que `atvN/` e `compiler/` têm o mesmo
   código.
3. `make clean && make` e o script de testes de **ambas** as pastas, sem
   warnings, antes de dar qualquer coisa como pronta.
4. Zip da entrega (não há `zip` na máquina): na raiz, `python3 -m zipfile -c
   atvN.zip atvN`; confira com `unzip -t`, extraia numa pasta limpa, `diff -r`
   com a original, `make` e testes na cópia extraída. Sem `bin/ obj/ asm/`.
5. Remover binário/linguagem anterior de `compiler/` é decisão do usuário.

## Build e teste sempre, nunca só "ler o código"

Depois de qualquer mudança em `include/`, `src/` ou `tests/`, rode
`make clean && make` e `tests/run_fun_tests.sh` da pasta. Já aconteceu de uma
entrega (`atv5/`) ter conteúdo trocado entre arquivos e não compilar — só
`make` revela isso.

Limitação conhecida (pré-existente, não é bug do compilador): os testes
aleatórios de `atv5/` podem acusar falha por divisão por zero nas amostras
(corrigido a partir de `atv6/`); a entrega antiga não foi alterada.

## A linguagem Fun (arquivos `fun_*`)

Pipeline: `fun_lexer` → `fun_parser` (AST com nós de açúcar) → `fun_semantic`
(tabelas de símbolos) → `fun_desugar` (reescreve a árvore para o núcleo) →
`--tree` / `--eval` (interpretador, métodos `eval`/`exec` da AST) / `--asm`
(`fun_codegen`). `src/fun.cpp` é o driver. Convenções:

- Arquivos de cada linguagem têm prefixo (`ec1_`, `fun_`) para conviver em
  `compiler/` sem colidir nomes. Siga o padrão ao criar uma etapa nova.
- Geração de código: resultado em `%rax`, temporários na pilha, nenhum
  registrador vivo através de chamadas. Rótulos `fun_<nome>` / `var_<nome>`
  (nunca colidem com o runtime); `Lfalso/Lfim/Linicio<n>` com contador único.
- Interpretador e assembly têm que dar o mesmo resultado, inclusive na ordem
  de avaliação (argumentos da direita para a esquerda; `< > ==` avaliam o
  operando direito primeiro) e no erro de limites de array (código 2).
  Divisão por zero é indefinida (SIGFPE) nos dois, documentado.
- Identificadores: letra seguida de letras/dígitos (sem `_`). Não há comentários
  nem `else if`, `!=`, `%`, `return` dentro de `if`/`while`/`for`.
- Testes: `tests/run_fun_tests.sh` (valor esperado × assembly × interpretador;
  `check_invalid` para erros por categoria; `check_limite` para erro de limites;
  `check_tree_eq` compara a árvore desaçucarada com o programa equivalente
  escrito no núcleo; programas grandes e aleatórios gerados na hora por
  `gen_par.awk` e `gen_arr.awk`).

## Git e autoria

- **Nunca** adicione `Co-Authored-By: Claude`, `Claude-Session:` nem
  "Generated with Claude Code" em commits/PRs deste repo (repositório
  acadêmico). Autor e committer são a identidade do aluno (`git config
  user.name`/`user.email`; confira antes de commitar).
- Peça confirmação antes de dar merge/push em `main`; confira `git log
  --oneline --graph --all` depois de qualquer merge.

## Avaliações "Marco" e apresentação

O professor usa checkpoints chamados "Marco N" (vídeo curto explicando
conceitos, código e processo) e, no fim, uma apresentação do Projeto Final.
Não exigem estrutura de pastas específica. O PDF do Marco geralmente é carregado
na conversa, não fica no repo — leia-o antes de montar material. O roteiro da
apresentação do Projeto Final está em `docs/ROTEIRO-APRESENTACAO.md`.
