// MYT-602 (2): calls to an overloaded function skipped argument validation
// (validateFunctionParameters returned early when the name had more than one
// overload), so a Bx<Tag> passed to a Bx<Num> parameter compiled. The call
// is now checked against the overload that resolution picked.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

function f(Bx<Num> b): int { return 1; }
function f(Bx<Num> b, int x): int { return 2; }

print(f(new Bx<Tag>(new Tag())));
