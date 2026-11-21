// arrays and scopes: shadowing in nested block, array vs scalar of same name
int shadow() {
  int a[3];
  a[1] = 5;
  {
    int a[2];
    a[1] = 9;
  }
  return a[1];
}

int scalarShadowsArray() {
  int a[3];
  a[0] = 2;
  {
    int a;
    a = 7;
  }
  return a[0];
}

int paramIndex(int i, float v) {
  float f[4];
  f[i] = v;
  return f[i] > 1.0;
}
