// MYT-541: a reflection failure stays catchable past the JIT and OSR
// thresholds.
//   (a) try/catch inside a loop that runs far past the OSR threshold: every
//       iteration catches (a loop holding a try is not OSR-compiled; the
//       lookup's library code is JIT-compiled after enough calls).
//   (b) a try around a hot loop with no try in its body (OSR-compiled), whose
//       JIT-compiled callee fails on iteration 5000: the exception leaves the
//       compiled code and reaches the catch. The call is not under an `if` in
//       the loop body, so the loop stays OSR-eligible.
import * from "../../lib/reflect/Class.mt";

class Target {
    public constructor() {
    }

    public function present(): int {
        return 1;
    }
}

function countMisses(Class cls, int n): int {
    int misses = 0;
    for (int i = 0; i < n; i = i + 1) {
        try {
            Method m = cls.getDeclaredMethod("absent", 0);
        } catch (NoSuchMethodException e) {
            misses = misses + 1;
        }
    }
    return misses;
}

function lookupAt(Class cls, int i): int {
    string name = "present";
    if (i == 5000) {
        name = "absent";
    }
    Method m = cls.getDeclaredMethod(name, 0);
    return m.getParameterCount() + 1;
}

function hotLoop(Class cls, int n): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        total = total + lookupAt(cls, i);
    }
    return total;
}

Class cls = Class::forName("Target");
print("misses=" + countMisses(cls, 20000));

int completed = -1;
try {
    completed = hotLoop(cls, 20000);
} catch (NoSuchMethodException e) {
    print("hot loop caught: " + e.getMessage());
}
print("completed=" + completed);

// Expected output:
// misses=20000
// hot loop caught: Method not found: absent
// completed=-1
