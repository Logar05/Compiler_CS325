#include <cstdio>
extern "C" { int shadow(); int scalarShadowsArray(); int paramIndex(int, float); }
int main() { printf("%d %d %d %d\n", shadow(), scalarShadowsArray(), paramIndex(3, 2.5f), paramIndex(0, 0.5f)); }
