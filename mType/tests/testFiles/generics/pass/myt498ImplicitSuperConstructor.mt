// MYT-498: a subclass constructor that does not call super(...) calls the
// parent's no-arg constructor, which runs the parent's field initializers.
// For a generic parent ("Base<Tag>") the parent was not found, so neither
// ran and the fields read 0.
class Tag { }

class Base<T> {
    public int n = 5;
    public int m;
    public constructor() { this.m = 7; }
}

class Implicit extends Base<Tag> { }

class Explicit extends Base<Tag> {
    public int own;
    public constructor() { this.own = 1; }
}

class Initializers<T> {
    public int k = 9;
}

class Child extends Initializers<Tag> { }

Implicit a = new Implicit();
Explicit b = new Explicit();
print(a.n + " " + a.m);
print(b.n + " " + b.m + " " + b.own);
print(new Child().k);

// Expected output:
// 5 7
// 5 7 1
// 9
