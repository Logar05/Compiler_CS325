#include <cstdio>

extern "C" {
int identity(int n);
int locals(int n);
int chain(int n);
float widen(int n);
int modifyParam(int n);
int shadow(int n);
}

int main() {
  printf("%d %d %d %f %d %d\n", identity(3), locals(4), chain(5), widen(6),
         modifyParam(1), shadow(0));
}