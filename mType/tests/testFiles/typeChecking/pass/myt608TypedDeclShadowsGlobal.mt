// MYT-608: a statement with a type declares a new variable even when a
// global or an outer local has the same name. It used to be checked (and
// auto-boxed) against the global as if it reassigned it: the ticket's loop
// was rejected with "Type mismatch: cannot assign Tag to Num", and an `int`
// local named like an `Int` global was boxed into an Int.
import * from "../../lib/primitives/Int.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

Num item = new Num(1);
for (int i = 0; i < 2; i++) {
    Tag item = new Tag();
}
print(item.v);

int n = 5;
function shadowString(): string {
    string n = "local";
    return n;
}
print(shadowString());
print(n);

Int count = 7;
function shadowBoxed(): int {
    int count = 3;
    count = count + 1;
    return count;
}
print(shadowBoxed());
print(count);

// Expected output:
// 1
// local
// 5
// 4
// 7
