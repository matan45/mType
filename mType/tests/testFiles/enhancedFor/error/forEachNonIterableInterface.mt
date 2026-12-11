// MYT-614 (item 1): an interface that does not extend Iterable is not a
// for-each source. Pinned to the "does not implement Iterable<T>" message; an
// interface-typed source used to fail earlier with "class definition not
// found", whatever it extended.
import * from "../../lib/primitives/Int.mt";

interface Counter {
    function next(): Int;
}

function drain(Counter c): void {
    for (Int v : c) {
        print(v.getValue());
    }
}
