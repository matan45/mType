// Statements that can never run are checked and leave nothing in the program:
// this file compiles to the code of unreachableCodeTwin.mt, which has none.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

interface Step {
    function apply(int n): int;
}

class Meter {
    public int total = 0;
    public Step next = n -> {
        return n + 1;
        Step never = m -> m + n + 111111;
    };

    public constructor(int start) {
        this.total = start;
        return;
        this.total = 222222;
        print("never in a constructor");
    }

    public function read(int n): int {
        match (n) {
            case 0 -> {
                return this.total;
                Int never = new Int(333333);
            }
            default -> {
                return this.next.apply(n);
                throw new Exception("never in a match");
            }
        }
    }
}

function tail(int k): int {
    return k + 1;
    string never = "never a local";
    float ratio = 98765.25;
    int local = 424242;
    Step step = n -> { try { return n + local; } finally { print("never in a lambda"); } };
    for (int i = 0; i < 3; i++) { if (i == 1) { continue; } break; }
    try { throw new Exception("never thrown"); } catch (Exception e) { print("never caught"); } finally { local = 1; }
    switch (never) { case "never matched": print(1); break; default: print(2); }
    while (true) { print("never in a loop"); }
}

function loops(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        if (i % 3 == 0) {
            continue;
            sum = sum + 555555;
            break;
        }
        try {
            if (i % 3 == 1) {
                sum = sum + 1;
                continue;
                return 666666;
            }
            sum = sum + 2;
        } finally {
            sum = sum + 1;
        }
        while (true) {
            break;
            continue;
            if (sum > 777777) { break; }
        }
    }
    return sum;
}

function cases(int k): int {
    switch (k) {
        case 0:
            return 5;
            print("never in a case");
        case 1:
            k = k + 10;
            break;
            k = 888888;
        default:
            throw new Exception("k is " + k);
            return 999999;
    }
    return k;
}

function constants(int k): int {
    if (false) { print("never in a branch"); return 123123; }
    if (true) { k = k + 1; } else { Step never = n -> n * 456456; }
    if (false) { k = 789789; } else { k = k + 2; }
    while (false) { k = k + 135135; if (k > 5) { break; } continue; }
    for (int i = k + 3; false; i++) { print("never " + i); }
    return k;
}

function endless(int k): int {
    while (true) {
        k = k + 1;
        if (k > 10) { return k; }
    }
    if (false) { print("never behind a loop"); }
}

int sum = 0;
Meter meter = new Meter(4);
for (int i = 0; i < 3000; i++) {
    sum = sum + tail(i) + loops(i % 7) + constants(i) + endless(i % 20) + cases(i % 2) + meter.read(i % 2);
}
print(sum);
print(loops(10));
print(constants(1));
try { cases(2); } catch (Exception e) { print(e.getMessage()); }
print(declaredLast(new Below(3)));
return;
int never = 246246;
print("never at the end" + never);

class Below {
    public int depth;
    public constructor(int depth) { this.depth = depth; }
}

function declaredLast(Below below): int {
    return below.depth * 2;
}
