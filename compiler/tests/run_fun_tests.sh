#!/bin/sh
# Testes automaticos do bin/fun.
#  - programas validos: compilar para assembly, montar, ligar, executar e comparar
#    o valor impresso com o esperado (e com o do interpretador);
#  - programas invalidos: o compilador tem que falhar (exit 1) com o tipo certo
#    de erro (lexico, sintatico ou semantico);
#  - acucar sintatico (Atividade 10): valores, igualdade da arvore desacucarada
#    com programas do nucleo escritos a mao e pares aleatorios acucar/nucleo;
#  - arrays (Projeto Final): valores, erros de limite em execucao (codigo 2 no
#    assembly e no interpretador), erros de compilacao, programas grandes e
#    aleatorios;
#  - programas grandes e aleatorios sao gerados na hora.
# Pode rodar de qualquer lugar; exige `make` antes, alem de `as` e `ld` (Linux x86-64).
set -u

cd "$(dirname "$0")/.."
BIN="./bin/fun"
OUT="asm"
mkdir -p "$OUT"

fail=0

# run_asm <arquivo.fun>: compila, monta, liga e executa; imprime a saida.
run_asm() {
    name="$(basename "$1" .fun)"
    "$BIN" "$1" >/dev/null || return 1
    as --64 -o "$OUT/$name.o" "$OUT/$name.s" || return 1
    ld -o "$OUT/$name" "$OUT/$name.o" || return 1
    timeout 20 "$OUT/$name"
}

check_valid() {
    file="$1"; expected="$2"
    got="$(run_asm "$file")"
    interp="$(timeout 20 "$BIN" --eval "$file" | tail -1)"
    if [ "$got" != "$expected" ]; then
        echo "FAIL $file: esperava '$expected', assembly imprimiu '$got'"
        fail=1
    elif [ "$interp" != "$expected" ]; then
        echo "FAIL $file: interpretador deu '$interp', esperava '$expected'"
        fail=1
    else
        echo "ok   $file -> $got"
    fi
}

# check_invalid <arquivo> <lexico|sintatico|semantico>
check_invalid() {
    file="$1"; kind="$2"
    msg="$("$BIN" "$file" 2>&1 >/dev/null)"
    status=$?
    case "$msg" in
        "Erro $kind"*) ;;
        *) echo "FAIL $file: esperava erro $kind, obteve '$msg'"; fail=1; return ;;
    esac
    if [ $status -ne 1 ]; then
        echo "FAIL $file: codigo de saida $status (esperava 1)"
        fail=1
    else
        echo "ok   $file -> erro $kind rejeitado"
    fi
}

# check_limite <file>: acesso a array fora dos limites em tempo de execucao.
# O assembly e o interpretador terminam com codigo 2 e mensagem em stderr.
check_limite() {
    file="$1"
    name="$(basename "$file" .fun)"
    "$BIN" "$file" >/dev/null || { echo "FAIL $file: nao compilou"; fail=1; return; }
    as --64 -o "$OUT/$name.o" "$OUT/$name.s" && ld -o "$OUT/$name" "$OUT/$name.o" || { echo "FAIL $file: montagem"; fail=1; return; }
    msg_asm="$(timeout 20 "$OUT/$name" 2>&1 >/dev/null)"; st_asm=$?
    msg_int="$(timeout 20 "$BIN" --eval "$file" 2>&1 >/dev/null)"; st_int=$?
    case "$msg_asm" in *"fora dos limites"*) ok_asm=1 ;; *) ok_asm=0 ;; esac
    case "$msg_int" in *"fora dos limites"*) ok_int=1 ;; *) ok_int=0 ;; esac
    if [ $st_asm -ne 2 ] || [ $st_int -ne 2 ] || [ $ok_asm -ne 1 ] || [ $ok_int -ne 1 ]; then
        echo "FAIL $file: asm=$st_asm ('$msg_asm') interpretador=$st_int ('$msg_int'); esperava codigo 2 e 'fora dos limites'"
        fail=1
    else
        echo "ok   $file -> erro de limites (codigo 2)"
    fi
}

# check_tree_eq <acucar.fun> <nucleo.fun>: a arvore (apos o desacucaramento)
# do programa com acucar sintatico tem que ser identica a do programa
# equivalente escrito diretamente na linguagem nucleo.
check_tree_eq() {
    a="$("$BIN" --tree "$1" 2>&1)"
    b="$("$BIN" --tree "$2" 2>&1)"
    if [ "$a" = "$b" ] && [ -n "$a" ]; then
        echo "ok   $1 == $2 (arvore)"
    else
        echo "FAIL $1: arvore diferente de $2"
        fail=1
    fi
}

# Exemplos do enunciado: abs, fib recursiva, f(x) com variaveis locais.
check_valid tests/fun_minimo.fun 42
# estouro ate o menor inteiro de 64 bits (imprime_num precisa dividir sem sinal)
check_valid tests/fun_menor_inteiro.fun -9223372036854775808
check_valid tests/fun_abs.fun 1705
check_valid tests/fun_fib.fun 89
check_valid tests/fun_locais_pdf.fun 131714583
check_valid tests/fun_ordem_params.fun 10798

# Funcoes com/sem parametros, com/sem variaveis locais.
check_valid tests/fun_sem_params.fun 20
check_valid tests/fun_sem_locais.fun 321
check_valid tests/fun_so_retorno.fun 5
check_valid tests/fun_muitos_params.fun 204

# Funcoes que chamam outras e chamadas dentro de expressoes.
check_valid tests/fun_cadeia.fun 168
check_valid tests/fun_args_chamadas.fun 1214
check_valid tests/fun_chamada_cond.fun 90
check_valid tests/fun_while_func.fun 1015015
check_valid tests/fun_init_global_local.fun 491260
check_valid tests/fun_recursao_local_cmds.fun 3025

# Recursao.
check_valid tests/fun_fatorial.fun 1307674368000
check_valid tests/fun_mdc.fun 21006
check_valid tests/fun_ackermann.fun 961
check_valid tests/fun_recursao_profunda.fun 4501500

# Escopo, variaveis globais e nomes iguais a simbolos do runtime.
check_valid tests/fun_esconde_global.fun 60100900
check_valid tests/fun_altera_global.fun 707
check_valid tests/fun_nomes_runtime.fun 1302
# Ordem de avaliacao (argumentos da direita p/ esquerda; comparacao: direita antes).
check_valid tests/fun_ordem_avaliacao.fun 32423022

# Erros lexicos.
check_invalid tests/fun_invalid_lexico.fun lexico

# Erros sintaticos.
for t in decl_sem_var sem_main main_sem_chaves var_em_main funcao_sem_chaves funcao_sem_parenteses \
         funcao_sem_return funcao_aninhada return_em_if var_apos_comando virgula_sobrando \
         virgula_sobrando_chamada virgula_dupla param_nao_id chamada_sem_fecha \
         palavra_chave_var palavra_chave_param chamada_comando lixo_final; do
    check_invalid "tests/fun_invalid_$t.fun" sintatico
done

# Erros semanticos: nomes (variavel/funcao nao declarada, escopo), aridade,
# tipo de entidade (variavel x funcao), recursao mutua e redeclaracoes.
for t in funcao_nao_declarada var_nao_declarada arg_nao_declarado declarada_depois \
         aridade_menos aridade_mais aridade_zero chamar_variavel chamar_local \
         funcao_como_variavel atribuir_funcao recursao_mutua \
         redecl_funcao redecl_global redecl_var_funcao param_repetido local_repetida local_igual_param \
         local_fora_da_funcao local_de_outra_funcao param_fora local_usada_antes global_depois \
         global_usa_propria local_usa_propria main_atrib_local_alheia; do
    check_invalid "tests/fun_invalid_$t.fun" semantico
done

# --- Atividade 10: acucar sintatico (desacucaramento) ---
# Cada transformacao do enunciado: compostas, <= >=, ++/--, negacao, if sem
# else, var sem inicializacao, && || !, for.
check_valid tests/fun_sugar_compostas.fun 201809
check_valid tests/fun_sugar_menor_igual.fun 1011110011
check_valid tests/fun_sugar_efeito_unica_vez.fun 83
check_valid tests/fun_sugar_incdec.fun 1003029
check_valid tests/fun_sugar_negacao.fun -93975810
check_valid tests/fun_sugar_if_sem_else.fun 11111203
check_valid tests/fun_sugar_var_sem_init.fun 1707
check_valid tests/fun_sugar_logicos.fun 18360
check_valid tests/fun_sugar_logicos_prec.fun 253
check_valid tests/fun_sugar_logicos_cond.fun 103718
check_valid tests/fun_sugar_for.fun 1248055
check_valid tests/fun_sugar_for_cond_chamada.fun 2006
check_valid tests/fun_sugar_primos.fun 25
check_valid tests/fun_sugar_fatorial_mdc.fun 36288000021

# Forma da arvore: com acucar == escrito a mao no nucleo.
for t in compostas incdec comparacao negacao logicos if_sem_else var_sem_init for; do
    check_tree_eq "tests/fun_arvore_$t.fun" "tests/fun_arvore_$t.core.fun"
done

# Erros lexicos / sintaticos / semanticos das extensoes.
for t in e_comercial barra_vertical; do
    check_invalid "tests/fun_invalid_$t.fun" lexico
done
for t in composta_sem_exp composta_sem_alvo incr_sem_ponto_virgula incr_em_atribuicao \
         incr_em_expressao incr_constante pre_incremento for_sem_parte for_sem_chaves for_com_var \
         for_ponto_virgula_sobrando for_cond_vazia for_sem_parenteses menor_igual_incompleto \
         menor_atrib exclama_sozinha var_sem_nome var_numero for_palavra_chave else_sem_if; do
    check_invalid "tests/fun_invalid_$t.fun" sintatico
done
for t in composta_nao_declarada incr_nao_declarada incr_funcao composta_funcao \
         composta_rhs_nao_declarada for_init_nao_declarada for_cond_nao_declarada \
         for_passo_nao_declarado for_corpo_nao_declarado neg_funcao_como_var \
         logico_nao_declarada logico_nao_declarada2 local_sem_init_usada_antes; do
    check_invalid "tests/fun_invalid_$t.fun" semantico
done

# Programas grandes (gerados).
N=3000
# expressao aninhada a esquerda / direita: N + 1
awk -v n=$N 'BEGIN { printf "main { return "; for (i=0;i<n;i++) printf "("; printf "1"; for (i=0;i<n;i++) printf " + 1)"; printf "; }\n" }' > "$OUT/fun_grande_esq.fun"
awk -v n=$N 'BEGIN { printf "main { return "; for (i=0;i<n;i++) printf "(1 + "; printf "1"; for (i=0;i<n;i++) printf ")"; printf "; }\n" }' > "$OUT/fun_grande_dir.fun"
check_valid "$OUT/fun_grande_esq.fun" $((N + 1))
check_valid "$OUT/fun_grande_dir.fun" $((N + 1))
# 500 funcoes encadeadas: f0(x) = x + 1, fi(x) = f(i-1)(x) + 1  ->  f499(0) = 500
awk 'BEGIN { print "fun f0(x) { return x + 1; }"
    for (i=1;i<500;i++) print "fun f" i "(x) { return f" (i-1) "(x) + 1; }"
    print "main { return f499(0); }" }' > "$OUT/fun_cadeia_500.fun"
check_valid "$OUT/fun_cadeia_500.fun" 500
# chamada aninhada inc(inc(...inc(0)...)) com 500 niveis
awk 'BEGIN { print "fun inc(x) { return x + 1; }"; printf "main { return "
    for (i=0;i<500;i++) printf "inc("; printf "0"; for (i=0;i<500;i++) printf ")"; print "; }" }' > "$OUT/fun_chamada_aninhada.fun"
check_valid "$OUT/fun_chamada_aninhada.fun" 500
# funcao com 100 variaveis locais: a_i = a_(i-1) + 1, retorna a99 -> x + 99
awk 'BEGIN { print "fun f(x) {"; print "var a0 = x;"
    for (i=1;i<100;i++) print "var a" i " = a" (i-1) " + 1;"
    print "return a99; }"; print "main { return f(1); }" }' > "$OUT/fun_100_locais.fun"
check_valid "$OUT/fun_100_locais.fun" 100
# funcao com 50 parametros: soma de p_i * (i+1) chamada com p_i = i+1 -> soma dos quadrados 1..50
awk 'BEGIN { printf "fun f("; for (i=0;i<50;i++) printf "%sp%d", (i?", ":""), i; print ") {"
    printf "return "; for (i=0;i<50;i++) printf "%sp%d * %d", (i?" + ":""), i, i+1; print "; }"
    printf "main { return f("; for (i=0;i<50;i++) printf "%s%d", (i?", ":""), i+1; print "); }" }' > "$OUT/fun_50_params.fun"
check_valid "$OUT/fun_50_params.fun" 42925

# recursao com 100000 niveis: soma(n) = n + soma(n-1) -> 5000050000 (o
# interpretador amplia a pilha sozinho)
awk 'BEGIN { print "fun soma(n) {\nvar r = 0;\nif n == 0 { r = 0; } else { r = n + soma(n - 1); }\nreturn r;\n}\nmain { return soma(100000); }" }' > "$OUT/fun_recursao_100k.fun"
check_valid "$OUT/fun_recursao_100k.fun" 5000050000

# Programas aleatorios: funcoes (aridade 0 a 3, com locais, chamando funcoes
# anteriores e as vezes alterando globais) + main com if/while/atribuicao e
# chamadas em expressoes (divisor sempre constante nao nula). O valor do
# assembly tem que bater com o do interpretador.
i=0
while [ $i -lt 40 ]; do
    awk -v seed=$i 'BEGIN {
        srand(seed + 1)
        for (v = 0; v < 4; v++) print "var v" v " = " int(rand() * 20) ";"
        for (v = 0; v < 3; v++) print "var k" v " = 0;"
        nf = 5
        for (f = 0; f < nf; f++) {
            ar[f] = int(rand() * 4)
            printf "fun f%d(", f
            for (p = 0; p < ar[f]; p++) printf "%sp%d", (p ? ", " : ""), p
            print ") {"
            nl = int(rand() * 3)
            nloc = 0
            for (l = 0; l < nl; l++) {
                printf "var l%d = ", l
                cur = f; ctxp = ar[f]; ctxl = nloc
                print expr(2) ";"
                nloc++
            }
            cur = f; ctxp = ar[f]; ctxl = nloc
            for (s = int(rand() * 3); s > 0; s--) fstmt()
            print "return " expr(3) ";"
            print "}"
        }
        cur = nf; ctxp = 0; ctxl = 0
        print "main {"
        for (s = 0; s < 6; s++) stmt(0)
        # o resultado mistura todas as globais, entao qualquer efeito errado aparece
        print "return v0 + v1 * 3 + v2 * 5 + v3 * 7 + " expr(3) ";"
        print "}"
    }
    # folha variavel: global, local ou parametro da funcao atual
    function leaf(   r) {
        r = rand()
        if (ctxp > 0 && r < 0.3) return "p" int(rand() * ctxp)
        if (ctxl > 0 && r < 0.5) return "l" int(rand() * ctxl)
        if (r < 0.8) return "v" int(rand() * 4)
        return int(rand() * 10)
    }
    # chamada a uma funcao anterior; os argumentos sao um nivel mais rasos, entao
    # a recursao sempre termina
    function call(d,   g, s, a) {
        if (cur == 0 || d <= 0) return leaf()
        g = int(rand() * cur)
        s = "f" g "("
        for (a = 0; a < ar[g]; a++) s = s (a ? ", " : "") expr(d - 1)
        return s ")"
    }
    function expr(d,   r, op) {
        if (d == 0 || rand() < 0.25) return (rand() < 0.2 && cur > 0) ? call(1) : leaf()
        r = int(rand() * 8)
        if (r == 5) return "(" expr(d - 1) " / " (int(rand() * 9) + 1) ")"
        if (r >= 6) return (cur > 0 && rand() < 0.6) ? call(d) : "(" expr(d - 1) " + " expr(d - 1) ")"
        op = substr("+-*<>=", r + 1, 1)
        if (op == "=") op = "=="
        return "(" expr(d - 1) " " op " " expr(d - 1) ")"
    }
    # comando dentro de funcao: atribuicao a local ou global, ou if
    function fstmt(   t, n) {
        t = int(rand() * 3)
        if (t == 0) { print "v" int(rand() * 4) " = " expr(2) ";"; return }
        if (t == 1 && ctxl > 0) { print "l" int(rand() * ctxl) " = " expr(2) ";"; return }
        print "if " expr(2) " {"
        print "v" int(rand() * 4) " = " expr(1) ";"
        print "} else {"
        print "v" int(rand() * 4) " = " expr(1) ";"
        print "}"
    }
    function stmt(d,   r, k, n) {
        r = int(rand() * 3)
        if (d >= 3) r = 0
        if (r == 0) { print "v" int(rand() * 4) " = " expr(3) ";"; return }
        if (r == 1) {
            print "if " expr(2) " {"
            for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
            print "} else {"
            for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
            print "}"
            return
        }
        k = "k" d
        print k " = 0;"
        print "while " k " < " (int(rand() * 4) + 1) " {"
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print k " = " k " + 1;"
        print "}"
    }' > "$OUT/fun_rand$i.fun"
    expected="$(timeout 20 "$BIN" --eval "$OUT/fun_rand$i.fun" 2>/dev/null | tail -1)"
    if [ -z "$expected" ]; then
        echo "FAIL $OUT/fun_rand$i.fun: interpretador nao produziu valor"
        fail=1
    else
        check_valid "$OUT/fun_rand$i.fun" "$expected"
    fi
    i=$((i + 1))
done

# Programas grandes com acucar (gerados).
# 3001 negacoes aninhadas: - - - ... 7 -> -7
awk 'BEGIN { printf "main { return "; for (i=0;i<3001;i++) printf "- "; print "7; }" }' > "$OUT/fun_neg_3001.fun"
check_valid "$OUT/fun_neg_3001.fun" -7
# 2000 incrementos, 500 decrementos e 500 "+= 2": 2000 - 500 + 1000 = 2500
awk 'BEGIN { print "var x;\nmain {"; for (i=0;i<2000;i++) print "x++;"; for (i=0;i<500;i++) print "x--;"; for (i=0;i<500;i++) print "x += 2;"; print "return x;\n}" }' > "$OUT/fun_incdec_muitos.fun"
check_valid "$OUT/fun_incdec_muitos.fun" 2500
# 20 fors aninhados, 2 iteracoes cada: 2^20 = 1048576
awk 'BEGIN { for (i=0;i<20;i++) print "var i" i ";"; print "var s;\nmain {"
    for (i=0;i<20;i++) print "for (i" i " = 0; i" i " < 2; i" i "++) {"
    print "s++;"; for (i=0;i<20;i++) print "}"; print "return s;\n}" }' > "$OUT/fun_for_aninhado.fun"
check_valid "$OUT/fun_for_aninhado.fun" 1048576
# 600 && encadeados (todos verdadeiros -> 1) e 600 || encadeados (so o ultimo verdadeiro -> 1)
awk 'BEGIN { printf "main { return "; for (i=0;i<600;i++) printf "%d && ", 2 + i; print "1; }" }' > "$OUT/fun_e_600.fun"
check_valid "$OUT/fun_e_600.fun" 1
awk 'BEGIN { printf "main { return "; for (i=0;i<600;i++) printf "0 || "; print "5; }" }' > "$OUT/fun_ou_600.fun"
check_valid "$OUT/fun_ou_600.fun" 1
# 300 ifs sem else em sequencia: cada um so vale quando x == i
awk 'BEGIN { print "var x;\nmain {"; for (i=0;i<300;i++) print "if x == " i " { x++; }"; print "return x;\n}" }' > "$OUT/fun_if_sem_else_300.fun"
check_valid "$OUT/fun_if_sem_else_300.fun" 300

# Programas aleatorios PAREADOS (tests/gen_par.awk): o mesmo programa escrito
# com acucar sintatico e so com a linguagem nucleo (formulas do enunciado
# onde valem). Os dois, no assembly e no interpretador, tem que dar o mesmo
# valor: um oraculo independente do desugar.
i=0
while [ $i -lt 40 ]; do
    S="$OUT/fun_par$i.fun"; C="$OUT/fun_par$i.core.fun"
    rm -f "$S" "$C"
    awk -v seed=$i -v fs="$S" -v fc="$C" -f tests/gen_par.awk
    expected="$(timeout 20 "$BIN" --eval "$C" 2>/dev/null | tail -1)"
    if [ -z "$expected" ]; then
        echo "FAIL $C: interpretador nao produziu valor"
        fail=1
    else
        check_valid "$C" "$expected"
        check_valid "$S" "$expected"
    fi
    i=$((i + 1))
done

# --- Projeto Final: arrays de inteiros ---
# var a[N]; (global ou local), a[i] como expressao e a[i] = e; como comando,
# com verificacao de limites em tempo de execucao.
check_valid tests/fun_arr_basico.fun 285081
check_valid tests/fun_arr_local.fun 36108
check_valid tests/fun_arr_zerado.fun 750
check_valid tests/fun_arr_recursao.fun 165
check_valid tests/fun_arr_crivo.fun 168
check_valid tests/fun_arr_bubble.fun 550730
check_valid tests/fun_arr_fib_memo.fun 2880067194370816120
check_valid tests/fun_arr_indice_array.fun 104523
check_valid tests/fun_arr_sombra.fun 305013
check_valid tests/fun_arr_param_apos_locais.fun 99457
check_valid tests/fun_arr_ordem.fun 10000110
check_valid tests/fun_arr_acucar.fun 1202
check_valid tests/fun_arr_tam1.fun 48
check_valid tests/fun_arr_matriz.fun 3825
check_valid tests/fun_arr_ultimo.fun 691

# Acesso fora dos limites (indice = tamanho, negativo, calculado, em funcao).
for t in leitura_igual escrita_igual negativo_var negativo_escrita local em_funcao_profunda \
         indice_calculado escrita_antes_valor; do
    check_limite "tests/fun_arr_erro_$t.fun"
done

# Erros sintaticos e semanticos dos arrays.
for t in composta_elemento incdec_elemento inicializador tamanho_variavel tamanho_vazio \
         sem_fecha_decl sem_ponto_virgula indice_vazio sem_fecha colchete_sobrando \
         colchete_sozinho atrib_sem_valor atrib_sem_igual tamanho_negativo array_param \
         var_apos_comando_array; do
    check_invalid "tests/fun_invalid_arr_$t.fun" sintatico
done
for t in const_fora const_negativa const_escrita_fora tamanho_zero tamanho_grande \
         local_tamanho_zero escalar_indexado escalar_indexado_escrita param_indexado sem_indice \
         atribuicao_array array_como_argumento nao_declarado nao_declarado_escrita \
         funcao_indexada funcao_indexada_escrita redeclarado redeclarado_escalar local_redeclarado \
         local_param incdec_array composta_array indice_nao_declarado indice_com_array \
         array_local_fora array_local_usado_antes for_array_nao_declarado; do
    check_invalid "tests/fun_invalid_arr_$t.fun" semantico
done

# Arrays grandes (gerados): global de 100000 elementos e local de 50000.
# soma de 0..99999 = 4999950000; local: soma de i*2 para i < 50000 = 2499950000
awk 'BEGIN { print "var a[100000];\nvar i;\nvar s;\nmain {\nfor (i = 0; i < 100000; i++) { a[i] = i; }\nfor (i = 0; i < 100000; i++) { s += a[i]; }\nreturn s;\n}" }' > "$OUT/fun_arr_grande_global.fun"
check_valid "$OUT/fun_arr_grande_global.fun" 4999950000
awk 'BEGIN { print "fun f() {\nvar v[50000];\nvar i;\nvar s;\nfor (i = 0; i < 50000; i++) { v[i] = i * 2; }\nfor (i = 0; i < 50000; i++) { s += v[i]; }\nreturn s;\n}\nmain { return f() + f(); }" }' > "$OUT/fun_arr_grande_local.fun"
check_valid "$OUT/fun_arr_grande_local.fun" 4999900000
# 200 arrays globais e 60 locais, cada um com um valor diferente
awk 'BEGIN { for (i=0;i<200;i++) print "var g" i "[3];"; print "fun f() {"; for (i=0;i<60;i++) print "var l" i "[2];"
    for (i=0;i<60;i++) print "l" i "[1] = " i ";"; printf "return 0"; for (i=0;i<60;i++) printf " + l" i "[1]"; print "; }"
    print "main {"; for (i=0;i<200;i++) print "g" i "[2] = " i ";"; printf "return f()"; for (i=0;i<200;i++) printf " + g" i "[2]"; print "; }" }' > "$OUT/fun_arr_muitos.fun"
check_valid "$OUT/fun_arr_muitos.fun" 21670

# Programas aleatorios com arrays (tests/gen_arr.awk): o valor do assembly tem
# que bater com o do interpretador.
i=0
while [ $i -lt 40 ]; do
    awk -v seed=$i -f tests/gen_arr.awk > "$OUT/fun_arr_rand$i.fun"
    expected="$(timeout 20 "$BIN" --eval "$OUT/fun_arr_rand$i.fun" 2>/dev/null | tail -1)"
    if [ -z "$expected" ]; then
        echo "FAIL $OUT/fun_arr_rand$i.fun: interpretador nao produziu valor"
        fail=1
    else
        check_valid "$OUT/fun_arr_rand$i.fun" "$expected"
    fi
    i=$((i + 1))
done

if [ $fail -eq 0 ]; then echo "Todos os testes passaram."; else echo "HOUVE FALHAS."; fi
exit $fail
