// MYT-600: generic type arguments are invariant in every position:
// the source is viewed as the target's class first: Child extends Base<Num>,
// so it is not a Base<Tag>.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Base<T> {
    public constructor() {}
}

class Child extends Base<Num> {
    public constructor() : super() {}
}

Base<Tag> base = new Child();
print("unreachable");
