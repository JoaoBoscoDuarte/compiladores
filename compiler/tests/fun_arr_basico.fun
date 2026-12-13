var a[10];
var i;
var s;
main {
  for (i = 0; i < 10; i++) { a[i] = i * i; }
  for (i = 0; i < 10; i++) { s += a[i]; }
  return s * 1000 + a[9];
}
