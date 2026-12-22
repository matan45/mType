// MYT-655: rows of 16+ in a multi-dimensional or jagged array start null too
// (the JIT shared the interpreter's builder for these).
class Animal {
    public int legs;
}

function rowsNull(): bool {
    Animal[][] grid = new Animal[2][16];
    Animal[][] jagged = new Animal[2][];
    jagged[1] = new Animal[16];
    return grid[0][0] == null && grid[1][15] == null && jagged[1][3] == null;
}

print("first: " + rowsNull());
int count = 0;
for (int i = 0; i < 3000; i = i + 1) {
    if (rowsNull()) { count = count + 1; }
}
print("null in " + count + " of 3000");

// Expected output:
// first: true
// null in 3000 of 3000
