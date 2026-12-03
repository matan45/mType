// MYT-608: a field declared `Box?` reads as nullable, and a null check on
// the field path narrows it until the path is assigned: `this.f`, a bare `f`
// (the same field), a path through a local (`h.box`), a chained path, the
// else branch, a guard clause, `&&`, the ternary and a loop condition (a
// store narrows nothing: a `Box?` field stays nullable until checked). Before MYT-608 the declared `?` was lost, so none of these
// reads were checked at all.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

class Holder {
    public Box? box;
    public constructor() {}

    public function viaThis(): int {
        if (this.box != null) {
            return this.box.value;
        }
        return -1;
    }

    public function viaBareName(): int {
        if (box != null) {
            return this.box.get();
        }
        return -1;
    }

    public function elseBranch(): int {
        if (this.box == null) {
            return -1;
        } else {
            return box.value;
        }
    }

    public function guardClause(): int {
        if (this.box == null) {
            return -1;
        }
        return this.box.value;
    }

    public function chained(): int {
        if (this.box != null && this.box.next != null) {
            return this.box.next.value;
        }
        return -1;
    }

    public function ternary(): int {
        return this.box != null ? this.box.value : -2;
    }

    public function walk(): int {
        int n = 0;
        while (this.box != null) {
            n = n + this.box.value;
            this.box = this.box.next;
        }
        return n;
    }
}

function viaLocal(Holder h): int {
    if (h.box != null) {
        return h.box.value;
    }
    return -1;
}

Holder empty = new Holder();
print(empty.viaThis());
print(empty.ternary());
Holder h = new Holder();
Box first = new Box(3);
first.next = new Box(4);
h.box = first;
print(h.viaThis());
print(h.viaBareName());
print(h.elseBranch());
print(h.guardClause());
print(h.chained());
print(h.ternary());
print(viaLocal(h));
print(h.walk());
h.box = new Box(7);
int s = 0;
for (int i = 0; i < 300; i = i + 1) {
    s = s + viaLocal(h);
}
print(s);

// Expected output:
// -1
// -2
// 3
// 3
// 3
// 3
// 4
// 3
// 3
// 7
// 2100
