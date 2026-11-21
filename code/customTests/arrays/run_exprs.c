// index expressions, nested access, element as argument, chained assignment,
// conversions, short-circuit and conditions with elements
extern int print_int(int X);

int foo(int k) { return k; }
float half(float x) { return x / 2; }

int complexIndex(int i, int j, int k) {
  int arr[20];
  arr[(i + 1) * (j - 2) + foo(k)] = 9;
  return arr[(i + 1) * (j - 2) + foo(k)] + arr[0];
}

int nestedAccess() {
  int a[5];
  a[0] = 3;
  a[3] = 42;
  return a[a[0]];
}

float elemAsArg() {
  int a[3];
  a[2] = 5;
  print_int(a[2]);
  return half(a[2]);
}

int chained(int i) {
  int a[4];
  int x;
  a[i] = x = 6;
  return a[i] * 10 + x;
}

float intIntoFloat() {
  float f[2];
  int a[2];
  float r;
  a[1] = 3;
  f[0] = a[1];
  r = a[1];
  return f[0] + r;
}

int boolIndex() {
  int a[2];
  a[true] = 8;
  return a[1];
}

int counter;
int bump() { counter = counter + 1; return 1; }

int shortCirc() {
  int a[2];
  counter = 0;
  if (a[0] != 0 && bump()) { counter = counter + 10; }
  a[1] = 1;
  if (a[1] == 1 || bump()) { counter = counter + 100; }
  return counter;
}

int loopOnElem() {
  int a[1];
  while (a[0] < 10) a[0] = a[0] + 3;
  return a[0];
}

int unaryElem() {
  int a[2];
  a[0] = 4;
  a[1] = -a[0];
  return a[1] + !a[0];
}
