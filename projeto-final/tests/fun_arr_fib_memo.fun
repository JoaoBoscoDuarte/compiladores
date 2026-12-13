var tab[91];
var i;
main {
  tab[1] = 1;
  for (i = 2; i <= 90; i++) { tab[i] = tab[i - 1] + tab[i - 2]; }
  return tab[90];
}
