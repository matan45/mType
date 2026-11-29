// MYT-565 probe 9u (LIMIT, tripwire): through a CHILD-interface receiver the
// lambda passed to a parent-interface method gets NO target type, so a body
// calling a method that `Int` does not have still compiles. The list is
// EMPTY, so the lambda never runs and nothing throws.
// Control: through the PARENT-interface receiver the same lambda is rejected
// at compile time (interface/error/probeLambdaOnParentInterfaceTypedViaParent.mt).
// Design element: MYT-581 AC2, "a lambda argument gets its target type from
// the selected signature, including methods inherited from parent interfaces".
// Tripwire: flips (compile error "Instance method 'noSuchMethod' not found")
// when child-interface receivers walk parent signatures.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Consumer.mt";

interface Coll<T> {
    function forEach(Consumer<T> action): void;
}

interface MyList<T> extends Coll<T> {
    function first(): T;
}

class ArrList<T> implements MyList<T> {
    private T[] data;
    private int n;
    public constructor() {
        this.data = new T[4];
        this.n = 0;
    }
    public function push(T item): void {
        this.data[this.n] = item;
        this.n = this.n + 1;
    }
    public function forEach(Consumer<T> action): void {
        for (int i = 0; i < this.n; i++) {
            action.accept(this.data[i]);
        }
    }
    public function first(): T { return this.data[0]; }
}

ArrList<Int> blank = new ArrList<Int>();
MyList<Int> blankViaChild = blank;
blankViaChild.forEach(y -> y.noSuchMethod());
print("compiled");

// Expected output:
// compiled
