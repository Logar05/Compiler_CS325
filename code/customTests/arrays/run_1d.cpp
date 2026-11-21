#include <cstdio>
extern "C" { int sumSquares(int); int zeroInit(); float floatArr(); int freshEachCall(); }
int main() {
  printf("%d %d %d %f\n", sumSquares(4), sumSquares(10), zeroInit(), floatArr());
  int a = freshEachCall(); int b = freshEachCall();
  printf("%d %d\n", a, b);
}
