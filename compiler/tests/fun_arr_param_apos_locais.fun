fun f(p, q) {
  var a[3];
  var x = p + 1;
  var b[2];
  var y = x + q;
  a[0] = p; a[2] = q; b[0] = x; b[1] = y;
  return a[0] * 1 + a[2] * 10 + b[0] * 100 + b[1] * 1000 + x + y * 10000;
}
main { return f(3, 5); }
