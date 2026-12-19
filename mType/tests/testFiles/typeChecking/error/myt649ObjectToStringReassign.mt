// MYT-649: reassigning a string variable with an object.
class Foo {
    public constructor() {}
}

Foo f = new Foo();
string s = "text";
s = f;
print(s);

// Expected error: Type mismatch: cannot assign object to string
