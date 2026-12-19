// MYT-649: a value of static type Object needs an explicit conversion, as in Java.
class Foo {
    public constructor() {}
}

Object o = new Foo();
string s = o;
print(s);

// Expected error: Type mismatch: cannot assign object to string
