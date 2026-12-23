// MYT-718: a library whose types and functions have the names of a program's
// (same-name-consumer). LibUser runs the library's own code on them.
class Counter {
    public static int total = 100;
    private int secret = 7;
    public constructor() {}
    public function reveal(): int { return this.secret; }
    public static function next(): int {
        Counter::total = Counter::total + 1;
        return Counter::total;
    }
}

interface Rule { function check(int a): string; }

class LibRule implements Rule {
    public constructor() {}
    public function check(int a): string { return "library rule"; }
}

class StrictLibRule extends LibRule {
    public constructor(): super() {}
}

function judge(StrictLibRule rule): string { return "library judge"; }

function helper(int a): string { return "library helper"; }

function pick(int a): string { return "library pick int"; }
function pick(string a): string { return "library pick string"; }

function kind(string a): string { return "library kind"; }

// Long enough not to be inlined, so the compiled function is called by name.
function step(int a): int {
    int r = a;
    for (int i = 0; i < 40; i++) {
        if (r % 7 == 3) { r = r + 2; } else { r = r + 1; }
        if (r > 1000000) { r = 0; }
    }
    return 1;
}

class LibUser {
    public static function calls(): string {
        return helper(1) + ", " + pick(1) + ", " + pick("a") + ", " + kind("a");
    }

    public static function once(): int { return step(1); }

    public static function steps(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + LibUser::once(); }
        return sum;
    }

    public static function counter(): int {
        Counter counter = new Counter();
        return counter.reveal() + Counter::next();
    }
}
