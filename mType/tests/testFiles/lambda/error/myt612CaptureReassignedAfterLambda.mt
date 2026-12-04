// MYT-612: a variable declared in a loop is captured by value when the
// lambda is created, so assigning it afterwards is rejected (Java: not
// effectively final); the lambda would not see the new value.
class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }

function go(): int {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        Box b = new Box(i);
        rs[i] = () -> b.value;
        b = new Box(9);
    }
    return rs[0].read();
}

print(go());
