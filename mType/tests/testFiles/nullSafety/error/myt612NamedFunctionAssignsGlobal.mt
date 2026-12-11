// MYT-612 (Kotlin's rule): a global that a function assigns is not narrowed
// by a null check: the function can run between the check and the use. This
// compiled and failed at run time.
class Box { public int value; public constructor(int v) { this.value = v; } }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

Box? current = find(1);
function clear(): void { current = null; }

if (current != null) {
    clear();
    print(current.value);
}
