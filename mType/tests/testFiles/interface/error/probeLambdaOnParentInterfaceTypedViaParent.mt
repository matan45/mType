// MYT-565 probe 9 control: through the PARENT-interface receiver (Coll<Int>)
// the lambda IS target-typed as Consumer<Int>, so calling a method that `Int`
// does not have is rejected at compile time. Together with
// probeLambdaOnParentInterfaceUntyped.mt this shows the child-interface
// receiver is the gap.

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
Coll<Int> c = full;
c.forEach(z -> z.noSuchMethod());

// Expected error: Instance method 'noSuchMethod' not found in class 'Int'
