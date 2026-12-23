// MYT-649: storing an object into a string field.
class Foo {
    public constructor() {}
}

class Holder {
    public string name;
    public constructor() { this.name = "x"; }
}

Holder h = new Holder();
h.name = new Foo();
print(h.name);

// Expected error: Type mismatch: cannot assign object to string
