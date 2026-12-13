fun primo(n) {
  var d;
  var r = 1;
  if n < 2 { r = 0; }
  for (d = 2; d * d <= n && r; d++) {
    if n - n / d * d == 0 { r = 0; }
  }
  return r;
}
var n;
var cont;
main {
  for (n = 1; n <= 50; n++) {
    cont += primo(n);
  }
  return cont;
}
