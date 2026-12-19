// MYT-649: storing an object into an int[] element.
class Foo {
    public constructor() {}
}

int[] counts = [1, 2];
counts[0] = new Foo();
print(counts[0]);

// Expected error: Type mismatch: cannot assign object to int
