// MYT-600: array dimension counts must match on assignment. Primitive arrays too.

int[][] grid = new int[2][2];
int[] flat = grid;
print("unreachable");
