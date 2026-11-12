#include <cstdio>

extern "C" {
int negInt(int a);
float negFloat(float a);
int negBool();
int doubleNeg(int m);
int notInt(int a);
int notFloat(float a);
int mixedUnary(int n, int m);
}

int main() {
  printf("%d %f %d %d %d %d %d %d\n", negInt(5), negFloat(2.5f), negBool(),
         doubleNeg(7), notInt(0), notInt(5), notFloat(0.0f), mixedUnary(2, 3));
}
