// ERROR: K(A) and K(A?) are one constructor, as f(A) and f(A?) are one method.
class A { public constructor() { } }
class K {
    public constructor(A x) { print("A"); }
    public constructor(A? x) { print("A?"); }
}
