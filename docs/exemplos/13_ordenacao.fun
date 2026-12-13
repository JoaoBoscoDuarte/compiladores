var v[6];
var i;
var j;
var t;
var r;
main {
  v[0] = 5; v[1] = 2; v[2] = 9; v[3] = 1; v[4] = 7; v[5] = 3;
  for (i = 0; i < 5; i++) {
    for (j = 0; j < 5 - i; j++) {
      if v[j] > v[j + 1] {
        t = v[j];
        v[j] = v[j + 1];
        v[j + 1] = t;
      }
    }
  }
  for (i = 0; i < 6; i++) {
    r = r * 10 + v[i];
  }
  return r;
}
