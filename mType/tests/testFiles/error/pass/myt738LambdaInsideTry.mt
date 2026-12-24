// MYT-738: a return in a lambda leaves the lambda, not the try statement around
// it: it used to run that statement's finally block.
import * from "../../lib/exceptions/Exception.mt";

interface Rule { function apply(int x): int; }

function call(Rule rule, int x): int { return rule.apply(x); }

function plain(): int {
    try {
        int r = call((x) -> { return x + 1; }, 4);
        print("lambda returned " + r);
        return r * 2;
    } finally {
        print("finally");
    }
}

function withItsOwn(): int {
    try {
        return call((x) -> {
            try {
                if (x > 3) { return x + 1; }
                return 0;
            } finally {
                print("lambda finally");
            }
        }, 4);
    } finally {
        print("finally");
    }
}

function inCatchAndFinally(): int {
    int sum = 0;
    try {
        throw new Exception("x");
    } catch (Exception e) {
        sum = call((x) -> { return x * 10; }, 1);
        print("catch " + sum);
    } finally {
        sum = sum + call((x) -> { return x * 100; }, 2);
        print("finally " + sum);
    }
    return sum;
}

function throwingLambda(): string {
    try {
        call((x) -> { throw new Exception("from the lambda"); }, 1);
        return "nothing";
    } catch (Exception e) {
        return e.getMessage();
    } finally {
        print("finally");
    }
}

print(plain());
print(withItsOwn());
print(inCatchAndFinally());
print(throwingLambda());
try {
    function twice(int n): int { return n * 2; }
    print(twice(4));
} finally {
    print("end of the script");
}
