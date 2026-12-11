// MYT-608: the long-name twin of myt602OverloadedFnArgMismatch. `Boxy<Num>`
// is compared as a class, like the two-letter `Bx<Num>` now is; with exactly
// one overload taking one argument, the error names the parameter mismatch
// (it used to be "no matching overload" for Boxy but the parameter message
// for Bx).
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Boxy<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

function f(Boxy<Num> b): int { return 1; }
function f(Boxy<Num> b, int k): int { return 2; }

print(f(new Boxy<Tag>(new Tag())));
