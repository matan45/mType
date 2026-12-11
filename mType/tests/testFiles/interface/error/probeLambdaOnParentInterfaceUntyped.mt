// MYT-565 probe 9u, flipped by MYT-614 (item 2): through a CHILD-interface
// receiver the lambda passed to a parent-interface method now gets its target
// type (Consumer<Int>), so a body calling a method that `Int` does not have is
// a compile error, as it already was through the PARENT-interface receiver
// (interface/error/probeLambdaOnParentInterfaceTypedViaParent.mt).
// Until MYT-614 a call through a child interface read only that interface's
// own signatures: the lambda was untyped and this file compiled (it was a
// pass fixture printing "compiled").
// Design element: MYT-581 AC2, "a lambda argument gets its target type from
// the selected signature, including methods inherited from parent interfaces".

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
print("unreachable: the lambda body does not compile");
