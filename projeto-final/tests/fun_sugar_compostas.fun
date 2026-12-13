var g = 10;
fun f(a) {
  var l = 3;
  l += a;
  l -= 1;
  l *= 2;
  l /= 3;
  a *= a + 7;
  return l * 1000 + a;
}
main {
  g += 5;
  g -= 2;
  g *= 3;
  g /= 4;
  return f(2) * 100 + g;
}
