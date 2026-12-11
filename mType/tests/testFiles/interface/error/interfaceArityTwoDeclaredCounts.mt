// MYT-614 (item 3): the method name is declared with two different parameter
// counts across the interface hierarchy (one on the parent, one on the
// child), and the call matches neither. The message lists both counts.
import * from "../../lib/primitives/Int.mt";

interface Acc<T> {
    function put(T a): void;
}

interface WideAcc<T> extends Acc<T> {
    function put(T a, T b): void;
}

function feed(WideAcc<Int> acc): void {
    acc.put(new Int(1), new Int(2), new Int(3));
}
