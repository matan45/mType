// MYT-738: an exception waits until the finally block has ended, whatever the
// block does: a try of its own used to throw it, or to lose it.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

function step(int way): void {
    if (way == 0) { throw new RuntimeException("step"); }
    print("step " + way);
}

function tryInFinally(int way): void {
    try {
        throw new Exception("waiting");
    } finally {
        try {
            step(way);
        } catch (RuntimeException e) {
            print("caught " + e.getMessage());
        }
        print("end of finally");
    }
}

function finallyInFinally(): void {
    try {
        throw new Exception("waiting");
    } finally {
        try {
            print("inner try");
        } finally {
            print("inner finally");
        }
        print("end of finally");
    }
}

// An exception that leaves the block takes the place of the waiting one.
function replaced(bool inTry): void {
    try {
        throw new Exception("waiting");
    } finally {
        if (inTry) {
            try {
                throw new Exception("new");
            } finally {
                print("inner finally");
            }
        }
        throw new Exception("newer");
    }
}

// A jump out of the block drops it.
function dropped(int way): string {
    int rounds = 0;
    for (int i = 0; i < 3; i++) {
        try {
            throw new Exception("dropped " + i);
        } finally {
            rounds++;
            if (way == 0) { break; }
            if (way == 1) { continue; }
            return "returned";
        }
    }
    try {
        print("next try");
    } catch (Exception e) {
        print("came back: " + e.getMessage());
    }
    return "rounds " + rounds;
}

function recursive(int n): void {
    try {
        throw new Exception("level " + n);
    } finally {
        if (n > 0) {
            try {
                recursive(n - 1);
            } catch (Exception e) {
                print("at " + n + " caught " + e.getMessage());
            }
        }
        print("finally " + n);
    }
}

function fromCatch(): void {
    try {
        throw new Exception("first");
    } catch (Exception e) {
        throw new Exception("second after " + e.getMessage());
    } finally {
        print("finally");
    }
}

function messageOf(int k): string {
    try {
        if (k == 0) { tryInFinally(0); }
        if (k == 1) { tryInFinally(1); }
        if (k == 2) { finallyInFinally(); }
        if (k == 3) { replaced(true); }
        if (k == 4) { replaced(false); }
        if (k == 5) { recursive(2); }
        if (k == 6) { fromCatch(); }
        return "nothing";
    } catch (Exception e) {
        return e.getMessage();
    }
}

for (int k = 0; k < 8; k++) { print(k + ": " + messageOf(k)); }
for (int way = 0; way < 3; way++) { print(dropped(way)); }
