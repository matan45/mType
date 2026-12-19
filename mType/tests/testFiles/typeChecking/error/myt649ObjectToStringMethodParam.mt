// MYT-649: an object argument for a string method parameter (any object was accepted).
class Foo {
    public constructor() {}
}

class Printer {
    public constructor() {}
    public function show(string s): void { print(s); }
}

Printer p = new Printer();
p.show(new Foo());

// Expected error: Method 'show' parameter 1 expects string but got object
