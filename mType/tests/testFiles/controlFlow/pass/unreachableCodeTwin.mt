// unreachableCode.mt without the statements that never run, on the same lines.
//
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

interface Step {
    function apply(int n): int;
}

class Meter {
    public int total = 0;
    public Step next = n -> {
        return n + 1;

    };

    public constructor(int start) {
        this.total = start;
        return;


    }

    public function read(int n): int {
        match (n) {
            case 0 -> {
                return this.total;

            }
            default -> {
                return this.next.apply(n);

            }
        }
    }
}

function tail(int k): int {
    return k + 1;








}

function loops(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        if (i % 3 == 0) {
            continue;


        }
        try {
            if (i % 3 == 1) {
                sum = sum + 1;
                continue;

            }
            sum = sum + 2;
        } finally {
            sum = sum + 1;
        }
        while (true) {
            break;


        }
    }
    return sum;
}

function cases(int k): int {
    switch (k) {
        case 0:
            return 5;

        case 1:
            k = k + 10;
            break;

        default:
            throw new Exception("k is " + k);

    }
    return k;
}

function constants(int k): int {

    k = k + 1;
    k = k + 2;

    int i = k + 3;
    return k;
}

function endless(int k): int {
    while (true) {
        k = k + 1;
        if (k > 10) { return k; }
    }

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



class Below {
    public int depth;
    public constructor(int depth) { this.depth = depth; }
}

function declaredLast(Below below): int {
    return below.depth * 2;
}
