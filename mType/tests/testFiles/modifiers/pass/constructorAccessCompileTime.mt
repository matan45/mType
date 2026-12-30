// MYT-543: the compile-time constructor access check allows what the runtime
// allows: a private constructor from inside its class (a static factory, a
// lambda in a method of the class) and a protected constructor from a
// subclass.

interface TokenMaker {
    function make(int id): Token;
}

class Token {
    private int id;

    private constructor(int id) {
        this.id = id;
    }

    public static function of(int id): Token {
        return new Token(id);
    }

    public static function maker(): TokenMaker {
        return x -> new Token(x);
    }

    public function getId(): int {
        return id;
    }
}

class Base {
    protected constructor() {
    }

    public function name(): string {
        return "base";
    }
}

class Derived extends Base {
    public constructor() : super() {
    }

    public function sibling(): Base {
        return new Base();
    }
}

print("factory: " + Token::of(3).getId());
print("lambda in class: " + Token::maker().make(4).getId());
print("protected from subclass: " + new Derived().sibling().name());

// Expected output:
// factory: 3
// lambda in class: 4
// protected from subclass: base
