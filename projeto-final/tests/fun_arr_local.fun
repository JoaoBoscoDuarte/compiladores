fun soma(n) {
  var v[8];
  var i;
  var s;
  for (i = 0; i < 8; i++) { v[i] = n + i; }
  for (i = 0; i < 8; i++) { s += v[i]; }
  return s;
}
main { return soma(1) * 1000 + soma(10); }
