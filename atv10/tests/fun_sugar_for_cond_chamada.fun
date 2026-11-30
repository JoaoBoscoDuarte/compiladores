var cont = 0;
var i = 0;
var soma = 0;
fun limite() {
  cont++;
  return 5;
}
fun dobro(x) { return x * 2; }
main {
  for (i = 0; i < limite(); i++) {
    soma += dobro(i);
  }
  return soma * 100 + cont;
}
