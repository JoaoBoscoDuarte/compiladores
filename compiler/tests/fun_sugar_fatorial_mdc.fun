var f = 1;
var k;
var a = 1071;
var b = 462;
var t;
main {
  for (k = 2; k <= 10; k++) { f *= k; }
  while b > 0 {
    t = a - (a / b) * b;
    a = b;
    b = t;
  }
  return f * 10000 + a;
}
