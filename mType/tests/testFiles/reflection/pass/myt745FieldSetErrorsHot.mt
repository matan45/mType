// MYT-745: the message of a refused Field.set names the field, also in hot code.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";
import * from "../../lib/exceptions/Exception.mt";
class Slot { public int v; public constructor(int v) { this.v = v; } }
class Holder { public Slot cur; public int n; private int hidden; public final int f;
    public constructor(Slot s) { this.cur = s; this.n = 0; this.hidden = 1; this.f = 2; } }

// Compiled; the callers have a `try`, which the interpreter runs.
function store(Field field, Holder h, int i): void {
    field.set(h, new Slot(i));
}
function storeAll(Field field, Holder h, int rounds): void {
    for (int i = 0; i < rounds; i++) { store(field, h, i % 100); }
}

Holder h = new Holder(new Slot(1));
Class c = Class::forName("Holder");
storeAll(c.getDeclaredField("cur"), h, 2000);
print(h.cur.v);
int failed = 0;
string[] names = ["cur", "n", "hidden", "f"];
for (int i = 0; i < 2000; i++) {
    Field field = c.getDeclaredField(names[i % 4]);
    try {
        store(field, h, i);
    } catch (Exception e) {
        failed = failed + 1;
        if (i < 4 || i > 1995) { print(names[i % 4] + ": " + e.getMessage()); }
    }
}
print(failed + " " + h.cur.v + " " + h.n);
