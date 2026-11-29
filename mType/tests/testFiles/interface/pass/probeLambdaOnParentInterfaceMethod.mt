// MYT-565 probe 9 (WORKS WITH LIMITS): a lambda is passed to a method that is
// declared on a PARENT interface (Coll.forEach), through a CHILD-interface
// typed receiver (MyList<Int>). It compiles and runs. The limit: the lambda
// gets no target type through the child receiver (see
// probeLambdaOnParentInterfaceUntyped.mt); `x.getValue()` resolves at runtime.
// Design element: forEach / removeIf on Collection, called through List<T>
// (MYT-573 / MYT-578).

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

ArrList<Int> full = new ArrList<Int>();
full.push(new Int(10));
full.push(new Int(20));
MyList<Int> viaChild = full;
viaChild.forEach(x -> print(x.getValue()));

// Expected output:
// 10
// 20
