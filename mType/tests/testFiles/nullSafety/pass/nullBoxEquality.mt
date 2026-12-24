// `==` and `!=` never fail on null: null equals only null.

import { Int } from "../../lib/primitives/Int.mt";
import { Float } from "../../lib/primitives/Float.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

function mark(string name, bool equal, bool unequal): void {
    print(name + ": " + equal + (equal == unequal ? " and != disagrees" : ""));
}

function ints(Int? n, Int? m, int i): void {
    mark("n == 2", n == 2, n != 2);
    mark("2 == n", 2 == n, 2 != n);
    mark("n == i", n == i, n != i);
    mark("i == n", i == n, i != n);
    mark("n == m", n == m, n != m);
    mark("n == new Int(2)", n == new Int(2), n != new Int(2));
    mark("new Int(2) == n", new Int(2) == n, new Int(2) != n);
    mark("n == 2.0", n == 2.0, n != 2.0);
    mark("2.0 == n", 2.0 == n, 2.0 != n);
    mark("n == i + 1", n == i + 1, n != i + 1);
    mark("n == null", n == null, n != null);
}
print("Int? null, null, 2"); ints(null, null, 2);
print("Int? 2, null, 2"); ints(new Int(2), null, 2);
print("Int? null, 2, 2"); ints(null, new Int(2), 2);
print("Int? 2, 2, 2"); ints(new Int(2), new Int(2), 2);

function floats(Float? f, Float? g, float x, int i): void {
    mark("f == 2.0", f == 2.0, f != 2.0);
    mark("f == 2", f == 2, f != 2);
    mark("f == x", f == x, f != x);
    mark("x == f", x == f, x != f);
    mark("i == f", i == f, i != f);
    mark("f == g", f == g, f != g);
}
print("Float? null, null"); floats(null, null, 2.0, 2);
print("Float? 2.0, 2.0"); floats(new Float(2.0), new Float(2.0), 2.0, 2);

function bools(Bool? b, Bool? c, bool x): void {
    mark("b == true", b == true, b != true);
    mark("b == false", b == false, b != false);
    mark("false == b", false == b, false != b);
    mark("b == x", b == x, b != x);
    mark("x == b", x == b, x != b);
    mark("b == c", b == c, b != c);
}
print("Bool? null, null"); bools(null, null, true);
print("Bool? false, false"); bools(new Bool(false), new Bool(false), true);

function strings(String? s, String? t, string x): void {
    mark("s == \"a\"", s == "a", s != "a");
    mark("\"a\" == s", "a" == s, "a" != s);
    mark("s == \"\"", s == "", s != "");
    mark("s == \"null\"", s == "null", s != "null");
    mark("s == x", s == x, s != x);
    mark("x == s", x == s, x != s);
    mark("s == t", s == t, s != t);
}
print("String? null, null"); strings(null, null, "a");
print("String? a, a"); strings(new String("a"), new String("a"), "a");

// A box without `?` that was never set holds null as well.
class Slots {
    public Int? number;
    public String? text;
    public Int[] row = new Int[2];
    public static Bool? flag = null;
}
Slots slots = new Slots();
Slots? none = null;
mark("field", slots.number == 0, slots.number != 0);
mark("text", slots.text == "", slots.text != "");
mark("element", slots.row[0] == 0, slots.row[0] != 0);
mark("elements", slots.row[0] == slots.row[1], slots.row[0] != slots.row[1]);
mark("static", Slots::flag == false, Slots::flag != false);
mark("?.", none?.number == 1, none?.number != 1);

function find(int key): Int? { return key == 1 ? new Int(10) : null; }
mark("call", find(1) == 10, find(1) != 10);
mark("call null", find(2) == 10, find(2) != 10);
mark("calls", find(2) == find(3), find(2) != find(3));

// The unknown type parameter and Object go the same way.
class Pair<T> {
    private T? first;
    private T? second;
    public constructor(T? first, T? second) { this.first = first; this.second = second; }
    public function same(): bool { return first == second; }
}
print(new Pair<Int>(null, new Int(1)).same() + " " + new Pair<Int>(null, null).same() + " " +
      new Pair<Int>(new Int(1), new Int(1)).same());
Object? o = null;
Int? n = null;
mark("Object", o == n, o != n);

// Neither side is skipped or evaluated twice.
int calls = 0;
function next(): Int? { calls++; return null; }
function count(): int { calls++; return calls; }
print((next() == count()) + " " + (count() != next()) + " " + calls);

Int? sure = new Int(5);
print(sure == 5 && sure != null ? sure.getValue() : -1);
