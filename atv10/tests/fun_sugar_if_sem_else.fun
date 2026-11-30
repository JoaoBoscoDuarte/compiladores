var x = 5;
var y = 0;
fun f(a) {
  var r = 0;
  if a > 3 { r = 1; }
  if a > 10 { r = 2; }
  if a < 3 { r = 3; } else { r += 10; }
  return r;
}
main {
  if x > 3 {
    if x > 4 { y += 1; }
    y += 10;
  }
  if x > 9 { y = 100; }
  return y * 1000000 + f(5) * 10000 + f(20) * 100 + f(1);
}
