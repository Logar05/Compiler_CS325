#include <cstdio>

extern "C" {
int absVal(int a);
int maxOf(int a, int b);
int intCond(int a);
int sumTo(int n);
int singleStmtLoop(int n);
int nested(int n);
int returnInLoop(int n);
}

int main() {
  printf("%d %d %d %d %d %d %d\n", absVal(-4), maxOf(3, 9), intCond(0),
         sumTo(4), singleStmtLoop(15), nested(3), returnInLoop(7));
}
