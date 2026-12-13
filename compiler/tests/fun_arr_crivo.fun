var comp[1000];
var i;
var j;
var cont;
main {
  for (i = 2; i < 1000; i++) {
    if comp[i] == 0 {
      cont++;
      for (j = i * i; j < 1000; j += i) { comp[j] = 1; }
    }
  }
  return cont;
}
