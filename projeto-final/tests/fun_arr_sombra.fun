var a[3];
var b = 7;
fun f() {
  var a[2];
  a[0] = 100; a[1] = 200;
  return a[0] + a[1];
}
fun g() {
  var b[2];
  b[1] = 50;
  return b[1] + b[0];
}
main {
  a[0] = 1; a[1] = 2; a[2] = 3;
  return f() * 1000 + g() * 100 + a[0] + a[1] + a[2] + b;
}
