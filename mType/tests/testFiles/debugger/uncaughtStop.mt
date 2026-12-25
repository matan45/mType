import * from "../lib/exceptions/IllegalStateException.mt";

function fails(int n): void {
    int local = n * 2;
    throw new IllegalStateException("x" + local);
}

function cleansUp(int n): void {
    try {
        fails(n);
    } finally {
        print("cleaned up");
    }
}

cleansUp(4);
