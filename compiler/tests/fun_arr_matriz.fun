var A[9];
var B[9];
var C[9];
var i;
var j;
var k;
var s;
main {
  for (i = 0; i < 9; i++) { A[i] = i + 1; B[i] = 9 - i; }
  for (i = 0; i < 3; i++) {
    for (j = 0; j < 3; j++) {
      for (k = 0; k < 3; k++) { C[i * 3 + j] = C[i * 3 + j] + A[i * 3 + k] * B[k * 3 + j]; }
    }
  }
  for (i = 0; i < 9; i++) { s += C[i] * (i + 1); }
  return s;
}
