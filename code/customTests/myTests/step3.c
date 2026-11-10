int identity(int n) {
  return n;
}

int locals(int n) {
  int x;
  int y;
  x = n;
  y = x;
  return y;
}

int chain(int n) {
  int a;
  int b;
  a = b = n;
  return a;
}

float widen(int n) {
  float f;
  f = n;
  return f;
}

int modifyParam(int n) {
  n = 7;
  return n;
}

int shadow(int n) {
  int x;
  x = 1;
  {
    int x;
    x = 2;
  }
  return x;
}