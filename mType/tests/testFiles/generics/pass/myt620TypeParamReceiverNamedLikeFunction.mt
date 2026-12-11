// MYT-620 (item 5): a call on a receiver typed by a type parameter is not
// matched against a top-level function of the same name. Such a call keeps
// the bare method name, and the only functions the program holds under a bare
// name are top-level and native ones, never the callee: the top-level
// `add(int, int, int)` below made `x.add(3)` fail to compile with
// "Method 'add' expects 2 parameter(s) but got 1". MYT-614 fixed the same for
// interface-typed receivers.

import * from "../../lib/primitives/Int.mt";

interface Adder {
    function add(Int v): int;
}

class Plus implements Adder {
    public function add(Int v): int { return v.getValue() + 1; }
}

// Named like the method, with another arity.
function add(int a, int b, int c): int { return a + b + c; }

class Use<T extends Adder> {
    public function go(T x): int { return x.add(new Int(3)); }
}

function <T extends Adder> viaFunction(T x): int { return x.add(new Int(4)); }

Plus p = new Plus();
print(new Use<Plus>().go(p));
print(viaFunction<Plus>(p));
print(add(1, 2, 3));

// Expected output:
// 4
// 5
// 6
