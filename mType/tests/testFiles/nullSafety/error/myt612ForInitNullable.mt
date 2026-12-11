// MYT-612: the `?` on a variable declared in a for-loop initializer is kept
// (`for (Box? b = ...; ...)` declared a non-nullable variable).
class Box { public int value; public constructor(int v) { this.value = v; } }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

int total = 0;
for (Box? b = find(0); total < 1; total = total + 1) {
    total = total + b.value;
}
print(total);
