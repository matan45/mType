// MYT-611: a null check made outside a lambda still holds inside it when the
// captured variable cannot be assigned before the lambda runs: no store
// after the lambda, none in a loop around it, none in another lambda or
// function. A store before the lambda, a same-named variable declared in
// another branch, and a `switch` elsewhere in the body change nothing.
class Box { public int value; public constructor(int value) { this.value = value; } }
interface Reader { function read(): int; }
function find(int n): Box? { if (n > 0) { return new Box(n); } return null; }

function guard(): int {
    Box? b = find(5);
    if (b == null) { return -1; }
    Reader r = () -> b.value;
    return r.read();
}

function assignedBefore(): int {
    Box? b = null;
    b = find(6);
    if (b != null) {
        Reader r = () -> b.value;
        return r.read();
    }
    return -1;
}

function siblingDeclaration(bool c): int {
    int total = 0;
    if (c) {
        Box? b = find(8);
        if (b != null) {
            Reader r = () -> b.value;
            total = total + r.read();
        }
    } else {
        Box? b = find(0);
        if (b == null) { total = total - 1; }
    }
    return total;
}

function withSwitch(int k): int {
    Box? b = find(9);
    int extra = 0;
    switch (k) {
        case 1: extra = 10; break;
        default: extra = 20; break;
    }
    if (b != null) {
        Reader r = () -> b.value + extra;
        return r.read();
    }
    return -1;
}

print(guard());
print(assignedBefore());
print(siblingDeclaration(true));
print(withSwitch(1));

Box? g = find(3);
if (g != null) {
    Reader top = () -> g.value;
    print(top.read());
}

// Expected output:
// 5
// 6
// 8
// 19
// 3
