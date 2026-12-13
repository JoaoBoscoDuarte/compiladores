var x = 1;
fun f(n) { n = n + 1; n = n - 1; return n; }
main { x = x + 1; x = x - 1; return f(x); }
