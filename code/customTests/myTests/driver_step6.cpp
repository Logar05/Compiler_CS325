#include <cstdio>

extern "C" int print_int(int X) {
  printf("print_int: %d\n", X);
  return 0;
}

extern "C" {
int nestedCalls(int a);
float callWithInt(int a);
int countTo(int n);
int fact(int n);
int shortCircuit(int a);
int printTest(int a);
}

int main() {
  printTest(42);
  printf("%d %f %d %d %d %d\n", nestedCalls(3), callWithInt(5), countTo(4),
         fact(5), shortCircuit(0), shortCircuit(1));
}
