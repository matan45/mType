// MYT-595 guard: the same parent interface reached through two paths is
// checked once and does not cause false errors. Left<L> and Right<R> both
// extend Top<...>, and Both implements Left<Int> and Right<Int>, so Top<Int>
// is reached twice with the same arguments.

import * from "../../lib/primitives/Int.mt";

interface Top<T> {
    function top(): T;
}

interface Left<L> extends Top<L> {
    function left(): int;
}

interface Right<R> extends Top<R> {
    function right(): int;
}

class Both implements Left<Int>, Right<Int> {
    private Int v;
    public constructor(Int v) { this.v = v; }
    public function top(): Int { return this.v; }
    public function left(): int { return 1; }
    public function right(): int { return 2; }
}

Both b = new Both(new Int(7));
Left<Int> l = b;
Right<Int> r = b;
Int t = l.top();
print(t.getValue());
print(l.left());
print(r.right());

// Expected output:
// 7
// 1
// 2
