// global arrays (zero initialised, shared between functions)
int g[5];
float gm[2][3];

void fill() {
  int i;
  i = 0;
  while (i < 5) { g[i] = i + 1; i = i + 1; }
  gm[1][2] = 1.5;
}

int sumG() {
  int i;
  int s;
  s = 0;
  i = 0;
  while (i < 5) { s = s + g[i]; i = i + 1; }
  return s;
}

float getGm() { return gm[1][2] + gm[0][0]; }
