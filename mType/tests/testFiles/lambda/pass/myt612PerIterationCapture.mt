// MYT-612: a variable declared in a loop is a new variable on every
// iteration, and a lambda created in that iteration keeps that iteration's
// value (Java's rule). All iterations shared one variable, so every lambda
// saw the last value ("2,2,2"), and a lambda over a for-each variable failed
// at run time after the loop. Each shape below printed a wrong answer.
import * from "../../lib/exceptions/Exception.mt";

class Box { public int value; public constructor(int v) { this.value = v; } }
interface Reader { function read(): int; }
interface Namer { function name(): string; }

function joined(Reader[] rs): string {
    string text = "";
    for (int i = 0; i < rs.length; i = i + 1) {
        if (i > 0) { text = text + ","; }
        text = text + rs[i].read();
    }
    return text;
}

function forBody(): Reader[] {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        Box b = new Box(i);
        rs[i] = () -> b.value;
    }
    return rs;
}

function whileBody(): Reader[] {
    Reader[] rs = new Reader[3];
    int i = 0;
    while (i < 3) {
        int v = i * 10;
        rs[i] = () -> v;
        i = i + 1;
    }
    return rs;
}

function forEachVariable(): Reader[] {
    Box[] boxes = [new Box(7), new Box(8), new Box(9)];
    Reader[] rs = new Reader[3];
    int i = 0;
    for (Box b : boxes) {
        rs[i] = () -> b.value;
        i = i + 1;
    }
    return rs;
}

function inferredLocal(): Reader[] {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        b = new Box(i + 100);
        rs[i] = () -> b.value;
    }
    return rs;
}

function assignedBeforeLambda(): Reader[] {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        int v = 0;
        v = i + 1;
        rs[i] = () -> v;
    }
    return rs;
}

function nestedLoops(): Reader[] {
    Reader[] rs = new Reader[4];
    int k = 0;
    for (int i = 0; i < 2; i = i + 1) {
        int outer = i * 10;
        for (int j = 0; j < 2; j = j + 1) {
            int inner = j;
            rs[k] = () -> outer + inner;
            k = k + 1;
        }
    }
    return rs;
}

function nestedLambda(): Reader[] {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        int v = i;
        rs[i] = () -> {
            Reader inner = () -> v * 2;
            return inner.read();
        };
    }
    return rs;
}

function catchVariable(): string {
    Namer[] ns = new Namer[2];
    for (int i = 0; i < 2; i = i + 1) {
        try {
            throw new Exception("e" + i);
        } catch (Exception e) {
            ns[i] = () -> e.getMessage();
        }
    }
    return ns[0].name() + "," + ns[1].name();
}

function sum(Reader[] rs): int {
    int total = 0;
    for (int i = 0; i < rs.length; i = i + 1) {
        total = total + rs[i].read();
    }
    return total;
}

print(joined(forBody()));
print(joined(whileBody()));
print(joined(forEachVariable()));
print(joined(inferredLocal()));
print(joined(assignedBeforeLambda()));
print(joined(nestedLoops()));
print(joined(nestedLambda()));
print(catchVariable());

Reader[] hot = forEachVariable();
int last = 0;
for (int t = 0; t < 3000; t = t + 1) {
    last = sum(hot);
}
print(last);

// Expected output:
// 0,1,2
// 0,10,20
// 7,8,9
// 100,101,102
// 1,2,3
// 0,1,10,11
// 0,2,4
// e0,e1
// 24
