var p[6];
var i;
var s;
main {
  p[0] = 3; p[1] = 5; p[2] = 0; p[3] = 4; p[4] = 1; p[5] = 2;
  for (i = 0; i < 6; i++) { s = s * 10 + p[p[p[i]]]; }
  return s;
}
