// 2D/3D arrays: row-major layout, distinct cells, nested loops
int trace() {
  int m[3][3];
  int i;
  int j;
  int t;
  i = 0;
  while (i < 3) {
    j = 0;
    while (j < 3) { m[i][j] = i * 10 + j; j = j + 1; }
    i = i + 1;
  }
  t = m[0][0] + m[1][1] + m[2][2];
  return t * 1000 + m[1][2] * 10 + m[2][1] / 10;
}

float cube(int i, int j, int k) {
  float c[3][3][4];
  int x;
  int y;
  int z;
  x = 0;
  while (x < 3) {
    y = 0;
    while (y < 3) {
      z = 0;
      while (z < 4) { c[x][y][z] = x * 100 + y * 10 + z; z = z + 1; }
      y = y + 1;
    }
    x = x + 1;
  }
  c[i][j][i + j] = c[i][j][i + j] + 0.5;
  return c[i][j][k];
}

int lastCell() {
  int b[2][3][4];
  b[1][2][3] = 7;
  b[0][0][0] = 1;
  return b[1][2][3] * 10 + b[0][0][0];
}
