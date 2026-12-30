// MYT-615: nulls and interface receivers.
// - A parameter the interface declares `?` takes null and nullable values.
// - A parameter typed by a type parameter (`T item`) takes null when the
//   receiver binds it to a nullable type (MYT-735).
// - A call on a null receiver is a NullPointerException naming the call, in
//   both tiers. The compiler marks every instance call's receiver non-null,
//   so the run-time check was skipped: the interpreter failed with
//   "CALL_METHOD requires an object instance or lambda" and compiled code with
//   "JIT: cannot call method 'test'". The null here is a field that nothing has set.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

interface Checker {
    function maybeCheck(Predicate<Int>? rule, Int x): bool;
}

class Runner implements Checker {
    public function maybeCheck(Predicate<Int>? rule, Int x): bool {
        if (rule == null) { return false; }
        return rule.test(x);
    }
}

interface Bag<T> {
    function put(T item): void;
    function count(): int;
}

class CountingBag<T> implements Bag<T> {
    private int n;
    private int nulls;
    public constructor() { this.n = 0; this.nulls = 0; }
    public function put(T item): void {
        this.n = this.n + 1;
        if (item == null) { this.nulls = this.nulls + 1; }
    }
    public function count(): int { return this.n * 10 + this.nulls; }
}

class Slot { public Predicate<Int> rule; }

// 1500 calls on a real predicate (enough to compile the loop), then one on
// the unset field when `last` is 1.
function countMatches(Slot[] rules, int last, Int x): int {
    int hits = 0;
    for (int i = 0; i <= 1500; i++) {
        if (rules[i / 1500 * last].rule.test(x)) { hits = hits + 1; }
    }
    return hits;
}

Checker checker = new Runner();
Predicate<Int>? none = null;
print("nullable parameter: " + checker.maybeCheck(null, new Int(1)) + " " + checker.maybeCheck(none, new Int(1)) +
      " " + checker.maybeCheck(v -> v.getValue() > 0, new Int(1)));

Bag<Int?> bag = new CountingBag<Int?>();
bag.put(new Int(1));
bag.put(null);
print("type parameter: " + bag.count());

Slot[] rules = [new Slot(), new Slot()];
rules[0].rule = v -> v.getValue() > 0;
print("all set: " + countMatches(rules, 0, new Int(1)));
try {
    print(countMatches(rules, 1, new Int(1)));
} catch (NullPointerException e) {
    print("null receiver: " + e.getMessage());
}
try {
    print(countMatches(rules, 1, new Int(1)));
} catch (NullPointerException e) {
    print("null receiver again: " + e.getMessage());
}

// Expected output:
// nullable parameter: false false true
// type parameter: 21
// all set: 1501
// null receiver: Cannot call method 'test' on null object
// null receiver again: Cannot call method 'test' on null object
