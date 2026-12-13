var a[40];
var i;
var j;
var x = 12345;
var t;
var s;
main {
  for (i = 0; i < 40; i++) {
    x = (x * 1103 + 12345) - (x * 1103 + 12345) / 10007 * 10007;
    a[i] = x - x / 1000 * 1000;
  }
  for (i = 0; i < 39; i++) {
    for (j = 0; j < 39 - i; j++) {
      if a[j] > a[j + 1] { t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; }
    }
  }
  for (i = 0; i < 40; i++) { s += a[i] * (i + 1); }
  return s;
}
