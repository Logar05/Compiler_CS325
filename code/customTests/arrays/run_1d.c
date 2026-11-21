// 1D int/float arrays: zero init, fill in loop, sum, widening into float array
int sumSquares(int n) {
  int a[10];
  int i;
  int s;
  i = 0;
  while (i < n) { a[i] = i * i; i = i + 1; }
  s = 0;
  i = 0;
  while (i < n) { s = s + a[i]; i = i + 1; }
  return s;
}

int zeroInit() {
  int a[5];
  float f[5];
  int i;
  int nonzero;
  nonzero = 0;
  i = 0;
  while (i < 5) {
    if (a[i] != 0 || f[i] != 0.0) { nonzero = nonzero + 1; }
    i = i + 1;
  }
  return nonzero;
}

float floatArr() {
  float f[3];
  f[0] = 1.5;
  f[1] = 2;
  f[2] = f[0] + f[1];
  return f[2];
}

int freshEachCall() {
  int a[2];
  a[0] = a[0] + 1;
  return a[0];
}
