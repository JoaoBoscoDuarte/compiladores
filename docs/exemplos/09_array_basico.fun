var v[10];
var i;
var soma;
main {
  for (i = 0; i < 10; i++) {
    v[i] = i * i;
  }
  for (i = 0; i < 10; i++) {
    soma += v[i];
  }
  return soma;
}
