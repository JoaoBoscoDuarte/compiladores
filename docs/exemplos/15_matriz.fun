var a[4];
var b[4];
var c[4];
var i;
var j;
var k;
main {
  a[0] = 1; a[1] = 2; a[2] = 3; a[3] = 4;
  b[0] = 5; b[1] = 6; b[2] = 7; b[3] = 8;
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      for (k = 0; k < 2; k++) {
        c[i * 2 + j] = c[i * 2 + j] + a[i * 2 + k] * b[k * 2 + j];
      }
    }
  }
  return c[0] * 1000000 + c[1] * 10000 + c[2] * 100 + c[3];
}
