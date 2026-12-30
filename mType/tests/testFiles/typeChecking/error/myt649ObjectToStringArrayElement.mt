// MYT-649: storing an object into a string[] element (string[] stores were not checked).
class Foo {
    public constructor() {}
}

string[] names = ["a", "b"];
names[0] = new Foo();
print(names[0]);

// Expected error: Type mismatch: cannot assign object to string
