# Gerador de programas aleatorios com arrays (usado por run_fun_tests.sh).
#   awk -v seed=N -f gen_arr.awk > programa.fun
# Arrays globais A[8], B[6], P[8] e, dentro de f0, o array local L[4]. Os
# indices sao sempre validos: constantes, o contador de um for de 0 a 7 (so
# em A e P, tamanho 8) ou P[...], cujos valores ficam entre 0 e 3.
BEGIN {
    srand(seed + 1)
    print "var A[8];\nvar B[6];\nvar P[8];"
    for (v = 0; v < 3; v++) print "var v" v " = " int(rand() * 20) ";"
    print "var k0;\nvar k1;"
    # f0 usa o array local L e os parametros p0, p1
    print "fun f0(p0, p1) {"
    print "var L[4];\nvar l0 = p0 + 1;\nvar j;"
    infun = 1; nk = 0; npar = 2
    for (s = 1 + int(rand() * 3); s > 0; s--) stmt(0)
    print "for (j = 0; j < 4; j++) { l0 = l0 * 3 + L[j]; }"
    print "return l0 + " expr(2) ";"
    print "}"
    infun = 0; npar = 0
    print "main {"
    print "for (k0 = 0; k0 < 8; k0++) { P[k0] = (k0 * 3 + 1) - (k0 * 3 + 1) / 4 * 4; }"
    for (s = 2 + int(rand() * 5); s > 0; s--) stmt(0)
    print "for (k0 = 0; k0 < 8; k0++) { v0 = v0 + A[k0] * (k0 + 1) + P[k0]; }"
    print "for (k0 = 0; k0 < 6; k0++) { v1 = v1 * 7 + B[k0]; }"
    print "return v0 + v1 * 3 + v2 * 5 + " expr(2) ";"
    print "}"
}
# indice valido para um array de tamanho n (n = 8 aceita o contador)
function idx(n,   r) {
    r = rand()
    if (n == 8 && nk > 0 && r < 0.4) return "k" int(rand() * nk)
    if (r < 0.7) return int(rand() * n)
    return "P[" (nk > 0 && rand() < 0.5 ? "k" int(rand() * nk) : int(rand() * 8)) "]"
}
function elem(   r) {
    r = int(rand() * 3)
    if (infun && rand() < 0.4) return "L[" idx(4) "]"
    if (r == 0) return "A[" idx(8) "]"
    if (r == 1) return "B[" idx(6) "]"
    return "P[" idx(8) "]"
}
function leaf(   r) {
    r = rand()
    if (npar > 0 && r < 0.2) return "p" int(rand() * npar)
    if (r < 0.5) return elem()
    if (r < 0.8) return "v" int(rand() * 3)
    return int(rand() * 10)
}
function expr(d,   r, op) {
    if (d == 0 || rand() < 0.25) return leaf()
    r = int(rand() * 9)
    if (r == 5) return "(" expr(d - 1) " / " (int(rand() * 9) + 1) ")"
    if (r == 6 && !infun) return "f0(" expr(d - 1) ", " expr(d - 1) ")"
    if (r >= 7) return "(" expr(d - 1) " + " expr(d - 1) ")"
    op = substr("+-*<>=", (r % 6) + 1, 1)
    if (op == "=") op = "=="
    return "(" expr(d - 1) " " op " " expr(d - 1) ")"
}
function lhs() {
    r = rand()
    if (infun && r < 0.3) return "L[" idx(4) "]"
    if (r < 0.5) return "A[" idx(8) "]"
    if (r < 0.7) return "B[" idx(6) "]"
    if (r < 0.8) return "v" int(rand() * 3)
    return "v" int(rand() * 3)
}
function stmt(d,   r, n, c) {
    r = int(rand() * 4)
    if (d >= 2) r = 0
    if (r == 0 || r == 3) { print lhs() " = " expr(2) ";"; return }
    if (r == 1) {
        print "if " expr(2) " {"
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "} else {"
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "}"
        return
    }
    if (nk >= 2 || infun) { print lhs() " = " expr(2) ";"; return }
    c = "k" nk
    nk++
    print "for (" c " = 0; " c " < 8; " c "++) {"
    for (n = 1 + int(rand() * 3); n > 0; n--) stmt(d + 1)
    print "}"
    nk--
}
