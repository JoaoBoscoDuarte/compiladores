# Gerador de programas aleatorios PAREADOS (usado por run_fun_tests.sh).
#   awk -v seed=N -v fs=<acucar.fun> -v fc=<nucleo.fun> -f gen_par.awk
# Escreve em `fs` um programa Fun com acucar sintatico (<=, >=, &&, ||, !,
# negacao, op=, ++/--, for, if sem else, var sem inicializacao) e em `fc` o
# programa equivalente escrito so com a linguagem nucleo, usando as formulas
# do enunciado onde elas valem ((A<B)+(A==B), (A+B)==2, 1-A para 0/1 ...).
# As funcoes geradas sao puras (so as globais da main mudam), entao repetir
# operandos nao altera o resultado. Divisores sao sempre constantes nao nulas.
#
# Cada expressao e uma string "acucar SEP nucleo SEP ehbool", onde ehbool = 1
# quando o valor so pode ser 0 ou 1.
BEGIN {
    srand(seed + 1)
    SEP = "\001"
    for (v = 0; v < 4; v++) {
        n = int(rand() * 20)
        if (n == 0 && rand() < 0.5) { print "var v" v ";" > fs; print "var v" v " = 0;" > fc }
        else { print "var v" v " = " n ";" > fs; print "var v" v " = " n ";" > fc }
    }
    for (v = 0; v < 3; v++) { print "var k" v ";" > fs; print "var k" v " = 0;" > fc }

    nf = 4
    for (f = 0; f < nf; f++) {
        ar[f] = int(rand() * 3)
        hdr = "fun f" f "("
        for (p = 0; p < ar[f]; p++) hdr = hdr (p ? ", " : "") "p" p
        hdr = hdr ") {"
        print hdr > fs; print hdr > fc
        print "var l0;" > fs; print "var l0 = 0;" > fc
        print "var kc;" > fs; print "var kc = 0;" > fc
        cur = f; ctxp = ar[f]; ctxl = 1
        for (st = int(rand() * 3); st > 0; st--) fstmt()
        # loop over the local counter kc: for (...) vs while (...)
        bnd = int(rand() * 3) + 1
        split(expr(2), q, SEP)
        print "for (kc = 0; kc < " bnd "; kc++) {" > fs
        print "l0 += " q[1] ";" > fs
        print "}" > fs
        print "kc = 0;" > fc
        print "while kc < " bnd " {" > fc
        print "l0 = l0 + " q[2] ";" > fc
        print "kc = kc + 1;" > fc
        print "}" > fc
        split(expr(3), q, SEP)
        print "return " q[1] ";" > fs
        print "return " q[2] ";" > fc
        print "}" > fs; print "}" > fc
    }

    cur = nf; ctxp = 0; ctxl = 0
    print "main {" > fs; print "main {" > fc
    for (st = 0; st < 6; st++) stmt(0)
    split(expr(3), q, SEP)
    print "return v0 + v1 * 3 + v2 * 5 + v3 * 7 + " q[1] ";" > fs
    print "return v0 + v1 * 3 + v2 * 5 + v3 * 7 + " q[2] ";" > fc
    print "}" > fs; print "}" > fc
}

function leaf(   r, t) {
    r = rand()
    if (ctxp > 0 && r < 0.3) t = "p" int(rand() * ctxp)
    else if (ctxl > 0 && r < 0.5) t = "l0"
    else if (r < 0.8) t = "v" int(rand() * 4)
    else t = int(rand() * 10)
    return t SEP t SEP "0"
}

# value of x as 0/1 (b == 1 when x is already 0 or 1)
function norm(x, b) { return b == "1" ? x : "((" x " == 0) == 0)" }

# call to an earlier function; arguments are one level shallower
function call(d,   g, a, p, ss, cc) {
    if (cur == 0 || d <= 0) return leaf()
    g = int(rand() * cur)
    ss = "f" g "("; cc = "f" g "("
    for (a = 0; a < ar[g]; a++) {
        split(expr(d - 1), p, SEP)
        ss = ss (a ? ", " : "") p[1]
        cc = cc (a ? ", " : "") p[2]
    }
    return ss ")" SEP cc ")" SEP "0"
}

function expr(d,   r, x, y, sa, ca, ba, sb, cb, bb, dv) {
    if (d == 0 || rand() < 0.25) return (cur > 0 && rand() < 0.2) ? call(1) : leaf()
    r = int(rand() * 13)
    if (r == 12) return (cur > 0) ? call(d) : leaf()
    split(expr(d - 1), x, SEP); split(expr(d - 1), y, SEP)
    sa = x[1]; ca = x[2]; ba = x[3]; sb = y[1]; cb = y[2]; bb = y[3]
    if (r == 0) return "(" sa " + " sb ")" SEP "(" ca " + " cb ")" SEP "0"
    if (r == 1) return "(" sa " - " sb ")" SEP "(" ca " - " cb ")" SEP "0"
    if (r == 2) return "(" sa " * " sb ")" SEP "(" ca " * " cb ")" SEP "0"
    if (r == 3) { dv = int(rand() * 9) + 1; return "(" sa " / " dv ")" SEP "(" ca " / " dv ")" SEP "0" }
    if (r == 4) return "(" sa " < " sb ")" SEP "(" ca " < " cb ")" SEP "1"
    if (r == 5) return "(" sa " == " sb ")" SEP "(" ca " == " cb ")" SEP "1"
    if (r == 6) return "(" sa " <= " sb ")" SEP "((" ca " < " cb ") + (" ca " == " cb "))" SEP "1"
    if (r == 7) return "(" sa " >= " sb ")" SEP "((" ca " > " cb ") + (" ca " == " cb "))" SEP "1"
    if (r == 8) return "(-" sa ")" SEP "(0 - " ca ")" SEP "0"
    if (r == 9) return "(!" sa ")" SEP (ba == "1" ? "(1 - " ca ")" : "(" ca " == 0)") SEP "1"
    if (r == 10) return "(" sa " && " sb ")" SEP "((" norm(ca, ba) " + " norm(cb, bb) ") == 2)" SEP "1"
    return "(" sa " || " sb ")" SEP "((" norm(ca, ba) " + " norm(cb, bb) ") > 0)" SEP "1"
}

# statement inside a function: only the local l0 is assigned (op= forms)
function fstmt(   p, t) {
    split(expr(2), p, SEP)
    t = int(rand() * 4)
    if (t == 0) { print "l0 = " p[1] ";" > fs; print "l0 = " p[2] ";" > fc }
    else if (t == 1) { print "l0 += " p[1] ";" > fs; print "l0 = l0 + " p[2] ";" > fc }
    else if (t == 2) { print "l0 -= " p[1] ";" > fs; print "l0 = l0 - " p[2] ";" > fc }
    else { print "l0 *= " p[1] ";" > fs; print "l0 = l0 * " p[2] ";" > fc }
}

# statement in main: assignments (op=, ++, --), if with/without else,
# for vs while, plain while
function stmt(d,   r, p, v, n, k, bnd, form) {
    r = int(rand() * 7)
    if (d >= 3) r = int(rand() * 3)
    v = "v" int(rand() * 4)
    split(expr(3), p, SEP)
    if (r == 0) { print v " = " p[1] ";" > fs; print v " = " p[2] ";" > fc; return }
    if (r == 1) { print v " += " p[1] ";" > fs; print v " = " v " + " p[2] ";" > fc; return }
    if (r == 2) {
        if (rand() < 0.5) { print v "++;" > fs; print v " = " v " + 1;" > fc }
        else { print v "--;" > fs; print v " = " v " - 1;" > fc }
        return
    }
    if (r == 3) {   # if without else
        print "if " p[1] " {" > fs; print "if " p[2] " {" > fc
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "}" > fs; print "} else { }" > fc
        return
    }
    if (r == 4) {   # if with else
        print "if " p[1] " {" > fs; print "if " p[2] " {" > fc
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "} else {" > fs; print "} else {" > fc
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "}" > fs; print "}" > fc
        return
    }
    k = "k" d
    bnd = int(rand() * 4) + 1
    if (r == 5) {   # for vs the equivalent while
        form = int(rand() * 3)
        if (form == 0) print "for (" k " = 0; " k " < " bnd "; " k "++) {" > fs
        else if (form == 1) print "for (" k " = 0; " k " < " bnd "; " k " += 1) {" > fs
        else print "for (" k " = " bnd "; " k " > 0; " k "--) {" > fs
        if (form == 2) { print k " = " bnd ";" > fc; print "while " k " > 0 {" > fc }
        else { print k " = 0;" > fc; print "while " k " < " bnd " {" > fc }
        for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
        print "}" > fs
        print (form == 2 ? k " = " k " - 1;" : k " = " k " + 1;") > fc
        print "}" > fc
        return
    }
    print k " = 0;" > fs; print k " = 0;" > fc
    print "while " k " < " bnd " {" > fs; print "while " k " < " bnd " {" > fc
    for (n = int(rand() * 3); n > 0; n--) stmt(d + 1)
    print k " = " k " + 1;" > fs; print k " = " k " + 1;" > fc
    print "}" > fs; print "}" > fc
}
