int absVal(int a) {
  if (a < 0) { return -a; }
  return a;
}

int maxOf(int a, int b) {
  int m;
  if (a > b) { m = a; } else { m = b; }
  return m;
}

int intCond(int a) {
  if (a) { return 1; } else { return 2; }
}

int sumTo(int n) {
  int s;
  s = 0;
  while (n > 0) { s = s + n; n = n - 1; }
  return s;
}

int singleStmtLoop(int n) {
  while (n > 10) n = n - 1;
  return n;
}

int nested(int n) {
  int count;
  int i;
  int j;
  count = 0;
  i = 0;
  while (i < n) {
    j = 0;
    while (j < n) {
      if (i == j) { count = count + 1; }
      j = j + 1;
    }
    i = i + 1;
  }
  return count;
}

int returnInLoop(int n) {
  int i;
  i = 0;
  while (i < 100) {
    if (i == n) { return i * 2; }
    i = i + 1;
  }
  return -1;
}
