fun dobro(x) {
  return x * 2;
}
fun soma3(a, b, c) {
  var t = a + b;
  return t + c;
}
main {
  return soma3(dobro(5), 20, 300);
}
