var i = 0;
var s = 0;
main {
  while i < 20 && s < 50 {
    if i > 3 && i < 8 || i == 15 {
      s += i;
    }
    if !(i < 17) { s += 1000; }
    i++;
  }
  return s * 100 + i;
}
