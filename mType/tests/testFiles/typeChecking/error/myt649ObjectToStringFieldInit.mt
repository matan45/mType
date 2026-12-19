// MYT-649: a string field initialized with an object.
class Foo {
    public constructor() {}
}

class Holder {
    public string name = new Foo();
    public constructor() {}
}

Holder h = new Holder();
print(h.name);

// Expected error: Type mismatch: cannot assign object to string
