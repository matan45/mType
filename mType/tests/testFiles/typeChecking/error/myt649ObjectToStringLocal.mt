// MYT-649: the same for a local of a function.
class Foo {
    public constructor() {}
}

function describe(): void {
    string s = new Foo();
    print(s);
}

describe();

// Expected error: Type mismatch: cannot assign object to string
