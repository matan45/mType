// A block, the body of a `case` and an arm of a `match` are scopes of their own,
// in a function as at the top level.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

interface Reader { function read(): int; }

function blocks(): void {
    int n = 1;
    {
        int n = 2;
        print(n);
        {
            n = 3;
            int m = 4;
            print(n + m);
        }
    }
    int m = 9;
    print(n + m);
}
blocks();

function captured(): Reader {
    Reader r;
    {
        int count = 5;
        r = () -> count++;
    }
    int other = 100;
    print(other);
    return r;
}
Reader r = captured();
print(r.read());
print(r.read());

function cases(int x): int {
    switch (x) {
        case 1: { int n = 1; return n; }
        case 2: { int n = 20; return n; }
        default: { string n = "three"; return n.length(); }
    }
}
print(cases(1));
print(cases(2));
print(cases(3));

function arms(Object? o): string {
    match (o) {
        case String s -> { int n = 1; return s + n; }
        case Int i -> { string n = "int "; return n + i; }
        case null -> { float n = 1.5; return "null " + n; }
        default -> { bool n = true; return "other " + n; }
    }
    return "";
}
print(arms(new String("a")));
print(arms(new Int(5)));
print(arms(null));
print(arms(new Object()));

function loop(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        { int part = i; sum += part; }
        { int part = 2 * i; sum += part; }
        switch (i % 3) {
            case 0: { int part = 1; sum += part; break; }
            default: { int part = 7; sum += part; }
        }
    }
    return sum;
}
print(loop(3000));
