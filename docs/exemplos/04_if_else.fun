fun maximo(a, b) {
  var r = b;
  if a > b {
    r = a;
  }
  return r;
}
fun abs(x) {
  var r = x;
  if x < 0 {
    r = -x;
  } else {
    r = x;
  }
  return r;
}
main {
  return maximo(17, 42) * 100 + abs(-8);
}
