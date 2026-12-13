var c = 0;
var d = 10;
fun f(n) {
  var i = 0;
  var t = 0;
  while i < n {
    i++;
    t += i;
  }
  n--;
  return t * 100 + n;
}
main {
  c++;
  c++;
  d--;
  return f(4) * 1000 + c * 10 + d;
}
