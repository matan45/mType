// MYT-647: compiled code calls a lambda through VirtualMachine::invokeLambda,
// which runs an async lambda through the async invocation driver (the
// interpreter pushes the lambda's frame itself). The driver resolved its
// promise with the lambda's own promise, so once start() was JIT-compiled
// (100 calls) one await gave a Promise instead of the value; --no-jit gave the
// value.
import * from "../../lib/primitives/Int.mt";

interface AsyncFunction {
    function async apply(int x): Promise<Int>;
}

function start(AsyncFunction f, int i): Promise<Int> {
    return f.apply(i);
}

AsyncFunction dbl = async x -> new Int(x * 2);
int sum = 0;
int promises = 0;
for (int i = 0; i < 300; i = i + 1) {
    Object r = await start(dbl, i);
    if (r isClassOf Int) {
        Int ri = (Int) r;
        sum = sum + ri.getValue();
    } else {
        promises = promises + 1;
    }
}
print("sum=" + sum);
print("promises after one await=" + promises);

// Expected output:
// sum=89700
// promises after one await=0
