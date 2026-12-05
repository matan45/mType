// MYT-572 (VM fix): a finally block that calls a method must not lose the
// exception it is finishing. Res is declared after Runner, so close() sits at a
// higher bytecode offset than the finally block; the RETURN at the end of
// close() used to count as "a return inside the finally" and swallowed the
// exception (the script then went on as if nothing was thrown).
import * from "../../lib/exceptions/RuntimeException.mt";

class Runner {
    public function run(Res r): void {
        try {
            throw new RuntimeException("boom");
        } finally {
            r.close();
        }
    }

    // A return inside the try: the swallowed exception used to send execution
    // back into the loop, re-running the finally until the stack overflowed.
    public function count(Res r): int {
        try {
            int n = 0;
            while (r.more()) {
                n = n + 1;
            }
            return n;
        } finally {
            r.close();
        }
    }
}

class Res {
    public int closes;
    constructor() { this.closes = 0; }
    public function more(): bool { throw new RuntimeException("boom from more"); }
    public function close(): void { this.closes = this.closes + 1; }
}

Res r = new Res();
try {
    new Runner().run(r);
    print("run: no exception");
} catch (RuntimeException e) {
    print("run: " + e.getMessage() + ", closes " + r.closes);
}
try {
    int n = new Runner().count(r);
    print("count: no exception " + n);
} catch (RuntimeException e) {
    print("count: " + e.getMessage() + ", closes " + r.closes);
}

// Expected output:
// run: boom, closes 1
// count: boom from more, closes 2
