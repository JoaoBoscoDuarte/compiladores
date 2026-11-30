var i = 0;
var s = 0;
main {
  i = 0;
  while i < 10 { s = s + i; i = i + 1; }
  i = 3;
  while i > 0 { s = s + 2; i = i - 1; }
  return s;
}
