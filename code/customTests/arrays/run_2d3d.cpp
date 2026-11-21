#include <cstdio>
extern "C" { int trace(); float cube(int, int, int); int lastCell(); }
int main() { printf("%d %f %f %d\n", trace(), cube(1, 2, 3), cube(2, 1, 0), lastCell()); }
