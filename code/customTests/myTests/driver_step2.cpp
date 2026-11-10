#include <cstdio>

extern "C" {
int five();
float half();
float widened();
void nothing();
}

int main() {
  nothing();
  printf("%d %f %f\n", five(), half(), widened());
}