var i = 0;
var j = 0;
var s = 0;
fun tri(n) {
  var k;
  var t = 0;
  for (k = 1; k <= n; k++) {
    t += k;
  }
  return t;
}
main {
  for (i = 0; i < 10; i = i + 1) {
    s += i;
  }
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 3; j++) {
      s += 100;
    }
  }
  for (i = 5; i < 5; i++) {
    s = 0;
  }
  for (i = 20; i > 0; i -= 7) {
    s += 1;
  }
  return s * 1000 + tri(10);
}
