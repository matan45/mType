// MYT-572 (VM fix): the finally-calls-a-method shape of
// finallyCalleeReturnKeepsException.mt, run past the JIT thresholds so the
// try/finally method and the callee are compiled. Every call must rethrow.
import * from "../../lib/exceptions/RuntimeException.mt";

class Runner {
    public function run(Res r, int i): int {
        try {
            if (i % 3 == 0) {
                throw new RuntimeException("boom");
            }
            return i;
        } finally {
            r.close();
        }
    }
}

class Res {
    public int closes;
    constructor() { this.closes = 0; }
    public function close(): void { this.closes = this.closes + 1; }
}

Runner runner = new Runner();
Res r = new Res();
int thrown = 0;
int sum = 0;
for (int i = 0; i < 3000; i++) {
    try {
        sum = sum + runner.run(r, i);
    } catch (RuntimeException e) {
        thrown = thrown + 1;
    }
}
print("thrown " + thrown + ", closes " + r.closes + ", sum " + sum);

// Expected output:
// thrown 1000, closes 3000, sum 3000000
