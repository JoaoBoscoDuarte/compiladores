var n = 0;
var r = 0;
fun tick(x) {
  n = n + 1;
  return x;
}
main {
  r = tick(3) <= tick(5);
  r += tick(5) >= tick(1);
  r += tick(1) && tick(0);
  r += tick(0) || tick(2);
  return n * 10 + r;
}
