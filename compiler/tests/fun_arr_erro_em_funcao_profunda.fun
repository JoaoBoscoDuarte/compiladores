var a[4];
fun g(n) { var r = 0; if n == 0 { r = a[n + 4]; } else { r = g(n - 1); } return r; }
main { return g(50); }
