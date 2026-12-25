// ERROR: no constructor takes null for the second argument.
class A { public constructor() { } }
class B { public constructor() { } }
class Pair {
    public constructor(A? a, A b) { }
    public constructor(A? a, B b) { }
}
A? none = null;
new Pair(none, none);
