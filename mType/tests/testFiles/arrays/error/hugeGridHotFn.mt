// A grid with more elements than an array can have, made in compiled code, ended
// the process without a message.
function rows(int n): int {
    int[][] grid = new int[n][n];
    return grid.length;
}

int sum = 0;
for (int i = 0; i < 1500; i++) { sum = sum + rows(3); }
print(sum);
print(rows(4000000000));
