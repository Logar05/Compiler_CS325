extern int print_int(int X);

int counter;

void incCounter() {
  counter = counter + 1;
}

int bump() {
  counter = counter + 1;
  return 1;
}

int square(int x) {
  return x * x;
}

int nestedCalls(int a) {
  return square(square(a));
}

float half(float x) {
  return x / 2;
}

float callWithInt(int a) {
  return half(a);
}

int countTo(int n) {
  counter = 0;
  while (counter < n) {
    incCounter();
  }
  return counter;
}

int fact(int n) {
  if (n <= 1) { return 1; }
  return n * fact(n - 1);
}

int shortCircuit(int a) {
  counter = 0;
  if (a != 0 && bump() > 0) {
    counter = counter + 10;
  }
  return counter;
}

int printTest(int a) {
  print_int(a);
  return a;
}
