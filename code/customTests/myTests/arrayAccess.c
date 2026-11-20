int foo(int k) { return k; }

int f(int i, int j, int k) {
  int arr[10];
  int arr2D[4][4];
  int x;
  x = arr[i];
  x = arr2D[i][j * 2];
  x = arr[(i + 1) * (j - 2) + foo(k)];
  x = foo(arr[2]);
  x = arr[arr[0]];
  return x;
}
