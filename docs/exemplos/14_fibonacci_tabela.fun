var f[50];
var i;
main {
  f[1] = 1;
  for (i = 2; i < 50; i++) {
    f[i] = f[i - 1] + f[i - 2];
  }
  return f[49];
}
