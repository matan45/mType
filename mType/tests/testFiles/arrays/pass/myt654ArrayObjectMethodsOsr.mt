// MYT-654: the same Object methods on arrays from a loop that is compiled
// on stack replacement (500 back-edges) and from an instance method called
// often enough to be JIT-compiled. Arrays are passed as parameters: a loop
// over global arrays stays in the interpreter.
import * from "../../lib/Object.mt";

class Probe {
    public constructor() { }
    public function score(Object x, Object alias, Object other): int {
        int s = 0;
        if (x.equals(alias)) { s = s + 1; }
        if (!x.equals(other)) { s = s + 1; }
        if (x.hashCode() == alias.hashCode()) { s = s + 1; }
        return s;
    }
}

function loopOnce(int[] arr, int[] other, int rounds): string {
    Object x = arr;
    Object alias = arr;
    int h0 = x.hashCode();
    int hits = 0;
    string text = "";
    for (int i = 0; i < rounds; i = i + 1) {
        if (x.hashCode() == h0) { hits = hits + 1; }
        if (x.equals(alias) && !x.equals(other)) { hits = hits + 1; }
        text = x.toString();
    }
    return text + " " + hits;
}

function viaMethod(Probe probe, int[] arr, int[] other, int rounds): int {
    int total = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        total = total + probe.score(arr, arr, other);
    }
    return total;
}

int[] values = new int[4];
int[] others = new int[4];
print(loopOnce(values, others, 5000));
print(viaMethod(new Probe(), values, others, 5000));

// Expected output:
// int[4] 10000
// 15000
