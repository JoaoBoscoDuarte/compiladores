fun f(k) { var v[3]; v[k] = 1; return v[0]; }
main { return f(1) + f(3); }
