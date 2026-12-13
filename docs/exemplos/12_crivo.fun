var composto[100];
var i;
var j;
var primos;
main {
  for (i = 2; i < 100; i++) {
    if composto[i] == 0 {
      primos++;
      for (j = i * i; j < 100; j += i) {
        composto[j] = 1;
      }
    }
  }
  return primos;
}
