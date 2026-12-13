// MYT-543: a protected constructor is not accessible from a class outside its
// hierarchy; the compile-time check names the calling class.

class Base {
    protected constructor() {
    }
}

class Stranger {
    public function build(): Base {
        return new Base();
    }
}

print("Should not reach here");
