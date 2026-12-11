// MYT-611: `string + array` formats the array in JIT-compiled code as the
// interpreter does. Compiled, it used to fail with "Invalid binary operation".
function tagInts(int[] xs): string {
    return "a=" + xs;
}

function tagGrid(int[][] g): string {
    return "g=" + g;
}

int[] row = [1, 2];
int[][] grid = new int[2][2];
grid[0][0] = 1;
grid[1][1] = 4;
string a = "";
string g = "";
for (int i = 0; i < 300; i = i + 1) {
    a = tagInts(row);
    g = tagGrid(grid);
}
print(a);
print(g);

// Expected output:
// a=[1, 2]
// g=[[1, 0], [0, 4]]
