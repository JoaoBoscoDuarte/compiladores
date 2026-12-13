fun fat(n) {
  var r = 1;
  if n > 1 {
    r = n * fat(n - 1);
  }
  return r;
}
fun fib(n) {
  var r = n;
  if n > 1 {
    r = fib(n - 1) + fib(n - 2);
  }
  return r;
}
main {
  return fat(10) * 100 + fib(10);
}
