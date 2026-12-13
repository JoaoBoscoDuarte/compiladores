var v[8];
var i;
var maior;
main {
  v[0] = 14; v[1] = 3; v[2] = 91; v[3] = 27;
  v[4] = 58; v[5] = 6;  v[6] = 73; v[7] = 40;
  maior = v[0];
  for (i = 1; i < 8; i++) {
    if v[i] > maior {
      maior = v[i];
    }
  }
  return maior;
}
