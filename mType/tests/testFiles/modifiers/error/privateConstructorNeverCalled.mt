// MYT-543: constructor access is checked at compile time: an inaccessible
// `new` fails even inside a function that never runs (the runtime check
// alone would let this script finish).

class Sealed {
    private constructor() {
    }

    public static function make(): Sealed {
        return new Sealed();
    }
}

function neverCalled(): Sealed {
    return new Sealed();
}

print("Should not reach here");
