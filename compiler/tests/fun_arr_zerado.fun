var g[4];
fun suja(x) {
  var v[4];
  var antes = v[0] + v[1] + v[2] + v[3];
  v[0] = x; v[1] = x; v[2] = x; v[3] = x;
  return antes + x;
}
main {
  return g[0] + g[3] + suja(5) * 10 + suja(7) * 100;
}
