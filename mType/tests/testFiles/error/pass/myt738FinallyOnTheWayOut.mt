// MYT-738: a jump runs the finally blocks it leaves, each once and innermost
// first, and no other. A break inside a loop that is itself inside the try used
// to end the try; a jump through several try statements skipped the outer
// finally blocks.
import * from "../../lib/exceptions/Exception.mt";

function loopInsideTry(): void {
    try {
        for (int i = 0; i < 4; i++) {
            if (i == 1) { continue; }
            if (i == 3) { break; }
            print("round " + i);
        }
        print("after the loop");
    } finally {
        print("finally");
    }
}

function switchInsideTry(int k): void {
    try {
        switch (k) {
            case 1: print("one"); break;
            default: print("other");
        }
        print("after the switch");
    } finally {
        print("finally");
    }
}

function loopInsideTryInsideLoop(): void {
    for (int k = 0; k < 2; k++) {
        try {
            int i = 0;
            while (true) {
                i++;
                if (i > k) { break; }
            }
            if (k == 1) { continue; }
            print("k " + k + " i " + i);
        } finally {
            print("finally " + k);
        }
    }
}

function throughTwo(int way): string {
    for (int i = 0; i < 2; i++) {
        try {
            try {
                if (way == 0) { break; }
                if (way == 1) { continue; }
                if (way == 2) { return "returned"; }
                print("no jump");
            } finally {
                print("inner " + i);
            }
        } finally {
            print("outer " + i);
        }
        print("end of round " + i);
    }
    return "end";
}

// The inner try statements have no finally block of their own.
function throughCatches(int way): string {
    for (int i = 0; i < 2; i++) {
        try {
            try {
                try {
                    if (way == 0) { break; }
                    if (way == 1) { continue; }
                    if (way == 2) { return "returned"; }
                    throw new Exception("thrown");
                } catch (Exception e) {
                    print("inner catch");
                    throw new Exception("again");
                }
            } catch (Exception e) {
                print("outer catch " + e.getMessage());
                if (way == 3) { return "from the catch"; }
            }
        } finally {
            print("finally " + i);
        }
    }
    return "end";
}

function outOfDoWhile(): void {
    int i = 0;
    do {
        try {
            i++;
            if (i == 2) { continue; }
            if (i == 4) { break; }
            print("round " + i);
        } finally {
            print("finally " + i);
        }
    } while (i < 9);
}

function forEachAndSwitch(int[] numbers): int {
    int sum = 0;
    for (int n : numbers) {
        try {
            switch (n) {
                case 1: sum = sum + 1; break;
                case 2: continue;
                case 3: return sum;
                default: sum = sum + 100;
            }
            sum = sum + 10;
        } finally {
            sum = sum + 1000;
            print("n " + n + " sum " + sum);
        }
    }
    return sum;
}

// The value was computed before the finally block changes the variable.
function valueOfReturn(): int {
    int n = 1;
    try {
        return n;
    } finally {
        n = 2;
        print("n is " + n);
    }
}

function returnInFinally(): int {
    try {
        return 1;
    } finally {
        try {
            return 2;
        } finally {
            print("inner finally");
        }
    }
}

loopInsideTry();
switchInsideTry(1);
switchInsideTry(2);
loopInsideTryInsideLoop();
for (int way = 0; way < 4; way++) { print("two: " + throughTwo(way)); }
for (int way = 0; way < 5; way++) { print("catches: " + throughCatches(way)); }
outOfDoWhile();
print(forEachAndSwitch([1, 2, 5, 3, 1]));
print(valueOfReturn());
print(returnInFinally());

// The same at the top level of a script.
try {
    for (int i = 0; i < 3; i++) {
        try {
            if (i == 0) { continue; }
            if (i == 2) { break; }
            print("top " + i);
        } finally {
            print("top finally " + i);
        }
    }
    print("top after the loop");
} finally {
    print("top outer finally");
}
