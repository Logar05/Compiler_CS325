#include <cstdio>
extern "C" { void fill(); int sumG(); float getGm(); }
int main() { int before = sumG(); fill(); printf("%d %d %f\n", before, sumG(), getGm()); }
