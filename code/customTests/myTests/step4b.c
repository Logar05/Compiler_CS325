int negInt(int a) {
  return -a;
}

float negFloat(float a) {
  return -a;
}

int negBool() {
  return -true;
}

int doubleNeg(int m) {
  return --m;
}

int notInt(int a) {
  return !a;
}

int notFloat(float a) {
  return !a;
}

int mixedUnary(int n, int m) {
  return -n + -m;
}
