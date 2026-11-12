#include <cstdio>

extern "C" {
int cmpMixed(int a, float b);
int geFloat(float a, float b);
int eqBool();
int neInt(int a, int b);
}

int main() {
  printf("%d %d %d %d\n", cmpMixed(1, 1.5f), geFloat(2.0f, 2.0f), eqBool(),
         neInt(3, 3));
}
