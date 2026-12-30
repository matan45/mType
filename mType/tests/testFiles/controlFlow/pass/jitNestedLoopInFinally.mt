// The loop of a finally block may stand inside another statement of the block.
// The exception and the return value that wait for the block are kept there
// too, when the loop was compiled in a round without either. The numbers in the
// braces before each try leave their kind in the slots the try uses.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/primitives/Int.mt";

interface Count { function upTo(int n): int; }

function inIf(int k): int {
    int sum = 0;
    { float a = k + 0.5; float b = a + 1.0; float c = b + 1.0; sum = (a + b + c) > 0.0 ? 0 : 1; }
    try {
        if (k == 2000) { throw new Exception("if " + k); }
        if (k > 1990) { return k; }
    } finally {
        if (k >= 0) { for (int i = 0; i < 4; i++) { sum = sum + i; } }
    }
    return sum;
}

function inSwitch(int k): string {
    int sum = 0;
    { float a = k + 0.5; float b = a + 1.0; float c = b + 1.0; sum = (a + b + c) > 0.0 ? 0 : 1; }
    try {
        if (k == 2000) { throw new Exception("switch " + k); }
        if (k > 1990) { return "early " + k; }
    } finally {
        switch (k % 2) {
            case 0: { int i = 0; while (i < 4) { sum = sum + i; i++; } break; }
            default: { int i = 0; do { sum = sum + i; i++; } while (i < 4); }
        }
    }
    return "sum " + sum;
}

function inInnerTry(int k): int {
    int sum = 0;
    { float a = k + 0.5; float b = a + 1.0; float c = b + 1.0; sum = (a + b + c) > 0.0 ? 0 : 1; }
    try {
        if (k == 2000) { throw new Exception("inner try " + k); }
        if (k > 1990) { return k * 2; }
    } finally {
        try {
            if (k % 7 == 0) { throw new RuntimeException("seven"); }
        } catch (RuntimeException e) {
            for (int i = 0; i < 4; i++) { sum = sum + 1; }
        } finally {
            { for (int i = 0; i < 4; i++) { sum = sum + i; } }
        }
    }
    return sum;
}

// The loop belongs to the lambda, not to the block.
function inLambda(int k): int {
    int sum = 0;
    { float a = k + 0.5; float b = a + 1.0; float c = b + 1.0; sum = (a + b + c) > 0.0 ? 0 : 1; }
    try {
        if (k == 2000) { throw new Exception("lambda " + k); }
        if (k > 1990) { return k * 3; }
    } finally {
        Count c = n -> { int s = 0; for (int i = 0; i < n; i++) { s = s + i; } return s; };
        sum = sum + c.upTo(4);
    }
    return sum;
}

// No loop in the block: what an earlier round left behind is not used again.
function rounds(int n): string {
    string seen = "";
    int total = 0;
    for (int k = 0; k < n; k++) {
        try {
            try {
                if (k % 5 == 1) { throw new Exception("r" + k); }
                if (k % 5 == 2) { continue; }
                if (k == n - 1) { return seen + " end " + total; }
            } finally {
                total = total + 1;
            }
            total = total + 100;
        } catch (Exception e) {
            if (k < 12) { seen = seen + e.getMessage() + " "; }
        }
    }
    return "not reached";
}

int all = 0;
int texts = 0;
int caught = 0;
for (int k = 0; k <= 2000; k++) {
    try { all = all + inIf(k); } catch (Exception e) { caught++; print("caught " + e.getMessage()); }
    try { texts = texts + (inSwitch(k) == "early " + k ? 1 : 0); } catch (Exception e) { caught++; print("caught " + e.getMessage()); }
    try { all = all + inInnerTry(k); } catch (Exception e) { caught++; print("caught " + e.getMessage()); }
    try { all = all + inLambda(k); } catch (Exception e) { caught++; print("caught " + e.getMessage()); }
}
print(all);
print(texts);
print(caught);
print(inIf(3) + " " + inSwitch(3) + " " + inInnerTry(3) + " " + inInnerTry(7) + " " + inLambda(3));
print(rounds(2000));

// Expected output:
// caught if 2000
// caught switch 2000
// caught inner try 2000
// caught lambda 2000
// 144708
// 9
// 4
// 6 sum 6 6 10 6
// r1 r6 r11  end 121899
