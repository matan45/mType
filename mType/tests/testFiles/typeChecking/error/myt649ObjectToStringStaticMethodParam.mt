// MYT-649: an object argument for a string parameter of a static method.
class Foo {
    public constructor() {}
}

class Util {
    public static function show(string s): void { print(s); }
}

Util::show(new Foo());

// Expected error: Method 'Util::show' parameter 1 expects string but got object
