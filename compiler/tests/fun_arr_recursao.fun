fun f(n) {
  var a[3];
  var r = 0;
  a[0] = n;
  a[1] = n * 2;
  if n > 0 { r = f(n - 1); }
  a[2] = a[0] + a[1];
  return a[2] + r;
}
main { return f(10); }
