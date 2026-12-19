// MYT-649: an object is not a string (it compiled, and the variable then held the object).
class Foo {
    public constructor() {}
}

string s = new Foo();
print(s);

// Expected error: Type mismatch: cannot assign object to string
