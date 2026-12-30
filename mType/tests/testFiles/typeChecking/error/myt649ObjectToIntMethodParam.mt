// MYT-649: an object argument for an int method parameter.
class Foo {
    public constructor() {}
}

class Counter {
    public constructor() {}
    public function add(int n): int { return n + 1; }
}

Counter c = new Counter();
print(c.add(new Foo()));

// Expected error: Method 'add' parameter 1 expects int but got object
