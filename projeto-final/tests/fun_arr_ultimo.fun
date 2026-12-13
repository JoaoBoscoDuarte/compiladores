var a[5];
var k = 4;
fun f() { var v[3]; var j = 2; v[j] = 6; return v[j]; }
main { a[k] = 9; a[0] = 1; return a[k] * 10 + a[0] + f() * 100; }
