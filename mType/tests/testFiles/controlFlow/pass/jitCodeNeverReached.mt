// A loop whose body always ends early has code that nothing reaches: the
// `i++` after a `return` or a `break`, the jump back at the end of a `while`.
// The same goes for what stands between the cases of a switch. Such code used
// to end the process once it was compiled; a text after the loop was enough.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

ArrayList<Int> three = new ArrayList<Int>();
three.add(new Int(1));
three.add(new Int(2));
three.add(new Int(3));
int[] numbers = [4, 5, 6];

function returnInFor(int a): int {
    for (int i = 0; i < 3; i++) {
        for (int j = i; j < 2; j++) { return a + j; }
        a += 10;
    }
    string text = "end " + a;
    return text.length();
}

function returnInBoth(int a): string {
    for (int i = a % 2; i < 1; i++) {
        for (int j = a % 4; j < 2; j++) { return "inner " + a; }
        return "outer " + a;
    }
    string text = "end " + a;
    return text;
}

function breakInFor(int a): int {
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) { sum += a + j; break; }
        for (int j = 0; j < 4; j++) { if (j == a % 5) { continue; } sum++; break; }
        if (i == a % 6) { break; } else { continue; }
    }
    string text = "sum " + sum;
    return text.length() + sum;
}

function endInWhile(int a): int {
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        while (true) { sum += i; if (sum % 7 == a % 7) { return sum; } break; }
        do { sum += 2; if (a % 3 == 0) { break; } continue; } while (sum < 20);
        while (sum < a) { sum += 5; return sum; }
    }
    string text = "sum " + sum;
    return text.length() + sum;
}

function endInForEach(int a): int {
    int sum = 0;
    for (Int x : three) {
        for (int i = 0; i < 3; i++) { sum += x.getValue(); break; }
        for (int n : numbers) { sum += n; if (a % 4 == 1) { continue; } break; }
        for (Int y : three) { if (a % 4 == 2) { return sum + y.getValue(); } break; }
    }
    for (int n : numbers) { for (int i = a % 5; i < 2; i++) { return sum + n; } }
    string text = "sum " + sum;
    return text.length() + sum;
}

// The text is a local of each case, and `default` stands before the others.
function endInSwitch(int a): int {
    int sum = 0;
    for (int i = 0; i < 6; i++) {
        switch ((a + i) % 5) {
            case 1: { for (int j = 0; j < 2; j++) { sum += j + 1; break; } continue; }
            default: { string text = "default " + a; sum += text.length(); }
            case 2: { string text = "two " + sum; if (a % 2 == 0) { return text.length(); } break; }
            case 3: { float half = a / 2.0; for (int j = 0; j < 2; j++) { return half > 9.0 ? sum : a; } }
        }
        sum++;
    }
    string text = "sum " + sum;
    return text.length() + sum;
}

// A call in the last place is compiled as a jump to the start.
function tailCalls(int a, int b): int {
    switch (a % 4) {
        case 1: return tailCalls(a - 1, b + 1);
        default: b += 3; break;
        case 2: return tailCalls(a + 1, b + 2);
        case 0: return b;
    }
    for (int i = 0; i < 2; i++) { return tailCalls(a + 1, b + i); }
    return b;
}

function throwInFor(int a): string {
    for (int i = 0; i < 3; i++) {
        for (int j = a; j < 0; j++) { throw new Exception("inner " + a); }
        switch (a) {
            case 1999: { while (true) { throw new Exception("while " + a); } }
            default: break;
            case 1998: throw new Exception("switch " + a);
        }
    }
    string text = "end " + a;
    return text;
}

function leaveEarly(int[] out, int a): void {
    for (int i = 0; i < 3; i++) {
        for (int j = a % 3; j < 2; j++) { out[0] = out[0] + j; return; }
        out[1] = out[1] + 1;
    }
    string text = "end " + a;
    out[2] = out[2] + text.length();
}

// Small enough to be inlined where they are called.
class Small {
    private int base = 0;
    public constructor(int base) { this.base = base; }
    public static function first(int a): int {
        for (int i = a % 3; i < 2; i++) { return i; }
        return a;
    }
    public function above(int a): int {
        for (int i = 0; i < 2; i++) { while (a > this.base) { return i + this.base; } break; }
        return a;
    }
}

function callsSmall(int a, Small small): int {
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) { sum += Small::first(a + i) + small.above(a % 9); break; }
    }
    string text = "sum " + sum;
    return text.length() + sum;
}

// One call that runs long enough for its loop to be compiled on the way.
function longLoop(int rounds): string {
    int sum = 0;
    for (int k = 0; k < rounds; k++) {
        for (int i = 0; i < 3; i++) { sum = (sum + k + i) % 9973; break; }
        for (int i = 0; i < 3; i++) { if (k == rounds - 1) { return "return " + sum; } break; }
        for (int n : numbers) { sum += n; if (k % 2 == 0) { break; } else { continue; } }
        string text = "round " + k;
        sum += text.length();
    }
    return "end " + sum;
}

int[] sums = new int[8];
int[] out = new int[3];
int texts = 0;
Small small = new Small(4);
for (int k = 0; k < 1998; k++) {
    string both = returnInBoth(k);
    string thrown = throwInFor(k);
    texts += both.length() + thrown.length();
    sums[0] = sums[0] + returnInFor(k);
    sums[1] = sums[1] + breakInFor(k);
    sums[2] = sums[2] + endInWhile(k);
    sums[3] = sums[3] + endInForEach(k);
    sums[4] = sums[4] + endInSwitch(k);
    sums[5] = sums[5] + tailCalls(k, 1);
    sums[6] = sums[6] + callsSmall(k, small);
    leaveEarly(out, k);
}
print("texts: " + texts);
print("sums: " + sums[0] + " " + sums[1] + " " + sums[2] + " " + sums[3]);
print("sums: " + sums[4] + " " + sums[5] + " " + sums[6]);
print("left early: " + out[0] + " " + out[1] + " " + out[2]);
print(longLoop(2000));

int total = 0;
for (int k = 0; k < 2000; k++) {
    for (int i = k % 3; i < 2; i++) { total += i; break; }
    while (k % 5 == 0) { total++; break; }
    for (Int x : three) { total += x.getValue(); break; }
    switch (k % 4) {
        case 1: total += 2; continue;
        default: total += 3; break;
        case 2: { for (int i = 0; i < 2; i++) { total += 4; break; } continue; }
    }
    string text = "total " + total;
    total += text.length();
}
print("total: " + total);

try { print(throwInFor(-1)); } catch (Exception e) { print("thrown: " + e.getMessage()); }
try { print(throwInFor(1998)); } catch (Exception e) { print("thrown: " + e.getMessage()); }
try { print(throwInFor(1999)); } catch (Exception e) { print("thrown: " + e.getMessage()); }

// Expected output:
// texts: 31746
// sums: 1995003 6010174 32620 54270
// sums: 13291 6490 2031216
// left early: 666 1998 4959
// return 2373
// total: 19476
// thrown: inner -1
// thrown: switch 1998
// thrown: while 1999
