#include <cstdio>
extern "C" int print_int(int X) { printf("print_int: %d\n", X); return 0; }
extern "C" { int complexIndex(int,int,int); int nestedAccess(); float elemAsArg(); int chained(int);
  float intIntoFloat(); int boolIndex(); int shortCirc(); int loopOnElem(); int unaryElem(); }
int main() {
  float h = elemAsArg();
  printf("%d %d %f %d %f %d %d %d %d\n", complexIndex(1, 3, 4), nestedAccess(), h, chained(2),
         intIntoFloat(), boolIndex(), shortCirc(), loopOnElem(), unaryElem());
}
