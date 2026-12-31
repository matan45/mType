// MYT-687, MYT-698: the same for a call that fails after it has waited, long
// after the function that made it has returned.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async broken(int n): Promise<Int> {
    await delay(3);
    throw new IllegalStateException("late and alone " + n);
}

function start(): int { broken(7); return 1; }

print("started " + start());
