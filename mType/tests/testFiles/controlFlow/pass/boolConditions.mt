// A condition is a bool or a Bool, wherever one is written: if, while, do,
// for, ?:, !, && and ||. A Bool counts by its value, also a false one.
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/collections/ArrayList.mt";

class Lamp {
    public Bool on = false;
    public Bool? broken = null;
    public int left;

    public constructor(int left) { this.left = left; }

    public function lit(): Bool { return this.on; }

    // One more step while there are any left.
    public function step(): Bool {
        this.left--;
        return this.left > 0;
    }
}

class Holder<T> {
    private T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
}

function branches(Lamp lamp): string {
    string out = "";
    if (lamp.on) { out += "if "; }
    if (!lamp.on) { out += "not "; }
    if (lamp.lit() || lamp.on) { out += "or "; }
    if (lamp.lit() && true) { out += "and "; }
    out += lamp.on ? "yes" : "no";
    return out;
}

function loops(): string {
    int count = 0;
    Lamp a = new Lamp(3);
    while (a.step()) { count++; }
    Lamp b = new Lamp(4);
    do { count += 10; } while (b.step());
    Lamp c = new Lamp(5);
    for (; c.step();) { count += 100; }
    return "loops " + count;
}

function generic(): string {
    Holder<Bool> no = new Holder<Bool>(false);
    ArrayList<Bool> flags = new ArrayList<Bool>();
    flags.add(true);
    flags.add(false);
    Predicate<Int> big = n -> n > 3;
    Supplier<Bool> never = () -> false;
    string out = no.get() ? "wrong" : "right";
    for (Bool flag : flags) { out += flag ? " t" : " f"; }
    if (big.test(4) && !big.test(3)) { out += " big"; }
    if (never.get()) { out += " wrong"; }
    return out;
}

function nullable(Lamp lamp): string {
    Bool? broken = lamp.broken;
    if (broken == null) { return "unknown"; }
    if (broken) { return "broken"; }
    return "fine";
}

// A null check before the operand is enough, in the same condition too.
function checked(Bool? b): string {
    string out = b != null && b ? "yes" : "no";
    out += b == null || !b ? " no" : " yes";
    out += b == true ? " yes" : " no";
    return out;
}

function async ready(bool value): Promise<Bool> { return value; }

function async waited(): Promise<String> {
    if (await ready(false)) { return "wrong"; }
    return await ready(true) ? "waited" : "wrong";
}

Lamp lamp = new Lamp(1);
print(branches(lamp));
lamp.on = true;
print(branches(lamp));
print(loops());
print(generic());
print(nullable(lamp));
lamp.broken = false;
print(nullable(lamp));
lamp.broken = true;
print(nullable(lamp));
print(checked(true) + ", " + checked(false) + ", " + checked(null));
print(await waited());

// Expected output:
// not no
// if or and yes
// loops 442
// right t f big
// unknown
// fine
// broken
// yes yes yes, no no no, no no no
// waited
