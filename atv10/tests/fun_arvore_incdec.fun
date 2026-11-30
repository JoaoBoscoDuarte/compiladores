var x = 1;
fun f(n) { n++; n--; return n; }
main { x++; x--; return f(x); }
