var u[1];
fun f() { var v[1]; v[0] = 8; return v[0]; }
main { u[0] = 4; return u[0] * 10 + f(); }
