import * from "../lib/exceptions/IllegalStateException.mt";

function thrower(int n): void {
    int local = n * 2;
    throw new IllegalStateException("x" + local);
}

function middle(int n): void {
    try {
        thrower(n);
    } finally {
        int cleaned = n;
    }
}

function outer(int n): int {
    try {
        middle(n);
    } catch (IllegalStateException e) {
        return 1;
    }
    return 0;
}

function again(): int {
    try {
        try {
            thrower(5);
        } catch (IllegalStateException e) {
            throw e;
        }
    } catch (IllegalStateException e) {
        return 2;
    }
    return 0;
}

class Loud {
    public constructor() {
    }

    public function toString(): string {
        thrower(7);
        return "loud";
    }
}

function throughNativeCall(): int {
    try {
        string text = "" + new Loud();
    } catch (IllegalStateException e) {
        return 3;
    }
    return 0;
}

int a = outer(1);
int b = again();
int c = throughNativeCall();
print("end " + (a + b + c));
