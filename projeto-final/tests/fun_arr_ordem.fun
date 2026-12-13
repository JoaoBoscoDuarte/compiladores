var a[200];
var c;
fun idx() { c = c + 1; return c; }
fun val() { c = c * 10; return c; }
main {
  a[idx()] = val();
  a[idx()] = val();
  return a[1] * 1000000 + a[110] + c;
}
