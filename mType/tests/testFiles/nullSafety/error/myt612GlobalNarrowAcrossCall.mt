// MYT-612: inside a function too, a global another function assigns is not
// narrowed (`h()` nulls `g` between the check and the read).
class Box { public int value; public constructor(int v) { this.value = v; } }

Box? g = new Box(3);
function h(): void { g = null; }
function k(): int {
    if (g != null) {
        h();
        return g.value;
    }
    return -1;
}

print(k());
