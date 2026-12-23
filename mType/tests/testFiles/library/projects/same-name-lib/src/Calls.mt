// MYT-718: every way the library's code calls step and slow, which the program
// (same-name-consumer/src/Calls.mt) declares too, with other results.
import * from "primitives/Int.mt";
import * from "Lib.mt";

interface StepFn { function apply(int a): int; }

function async slow(int a): Promise<Int> { return new Int(step(a)); }

class CallUser {
    public static function apply(StepFn f, int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + f.apply(i); }
        return sum;
    }

    public static function make(): StepFn { return a -> step(a); }

    public static function lambdas(int n): int {
        StepFn f = a -> step(a);
        return CallUser::apply(f, n);
    }

    public static function async awaited(int n): Promise<Int> {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Int v = await slow(i);
            sum = sum + v.getValue();
        }
        return new Int(sum);
    }
}
