var a[6];
var i;
var s;
fun maior(x, y) { var r = y; if x >= y { r = x; } return r; }
main {
  for (i = 0; i < 6; i++) { a[i] = (i * 7) - (i * 7) / 4 * 4 - 1; }
  for (i = 0; i < 6; i++) {
    if a[i] <= 1 && a[i] >= 0 { s += 1; }
    if !a[i] || -a[i] > 1 { s += 10; }
  }
  return s * 100 + maior(a[2], a[5]);
}
