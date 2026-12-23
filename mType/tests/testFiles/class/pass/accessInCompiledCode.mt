// Private and protected methods in hot code: compiled code checks the calling
// class when a call site first runs. The calls below are allowed, and first
// run after the code around them is compiled.

interface IntSource { function next(): int; }

class Vault {
    private int secret;
    public constructor(int secret) { this.secret = secret; }
    private function open(): int { return this.secret; }
    private static function bonus(): int { return 2; }
    protected function rate(): int { return 3; }

    public function own(int k): int { if (k > 4000) { return this.open() + Vault::bonus() + this.rate(); } return 0; }

    // A static method called from global code: its class is Vault.
    public static function read(Vault v, int k): int {
        int sum = 0;
        if (k > 4000) { sum = v.open() + v.secret + Vault::bonus() + v.rate(); }
        for (int i = 0; i < 3; i++) { sum += i; }
        return sum;
    }

    public function throughLambda(int times): int {
        IntSource source = () -> { return this.open() + this.secret + Vault::bonus() + this.rate(); };
        int sum = 0;
        for (int i = 0; i < times; i++) { if (i > 4000) { sum += source.next(); } }
        return sum;
    }

    public function lambdaLoop(int times): int {
        IntSource source = () -> {
            int sum = 0;
            for (int i = 0; i < times; i++) { if (i > 4000) { sum += this.open() + this.secret + this.rate(); } }
            return sum;
        };
        return source.next();
    }
}

class Bank extends Vault {
    public constructor(int secret): super(secret) {}
    protected function rate(): int { return 30; }
    public function rates(int k): int { if (k > 4000) { return this.rate() + super.rate(); } return 0; }
}

function ownLoop(Vault v, int times): int {
    int sum = 0;
    for (int i = 0; i < times; i++) { sum += v.own(i); }
    return sum;
}
function staticLoop(Vault v, int times): int {
    int sum = 0;
    for (int i = 0; i < times; i++) { sum += Vault::read(v, i); }
    return sum;
}
function bankLoop(Bank b, int times): int {
    int sum = 0;
    for (int i = 0; i < times; i++) { sum += b.rates(i); }
    return sum;
}

// Inherited methods first run on an object of the subclass: what counts is
// the class whose code runs, not the class of the object.
print("inherited " + new Bank(7).own(5000) + " " + Vault::read(new Bank(7), 5000) + " " +
      new Bank(7).throughLambda(4003) + " " + new Bank(7).lambdaLoop(4003));

Vault plain = new Vault(5);
Bank bank = new Bank(7);
print("own " + ownLoop(plain, 6000) + " " + ownLoop(bank, 6000));
print("static " + staticLoop(plain, 6000) + " " + staticLoop(bank, 6000));
print("lambda " + plain.throughLambda(6000) + " " + bank.throughLambda(6000));
print("lambda loop " + plain.lambdaLoop(6000) + " " + bank.lambdaLoop(6000));
print("bank " + bankLoop(bank, 6000));
