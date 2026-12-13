fun somaquadrados(n) {
  var t[5];
  var i;
  var s;
  for (i = 0; i < 5; i++) {
    t[i] = (n + i) * (n + i);
  }
  for (i = 0; i < 5; i++) {
    s += t[i];
  }
  return s;
}
main {
  return somaquadrados(1) * 1000 + somaquadrados(2);
}
