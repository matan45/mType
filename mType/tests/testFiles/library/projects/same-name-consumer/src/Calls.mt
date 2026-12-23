// MYT-718: a lambda, an async function and a call from a third program reach
// the functions of the program whose code they are, also when compiled. The
// program's step gives 100, the library's 1.
import * from "primitives/Int.mt";
import lib "SameNameLib";
import lib "SameNameSecondLib";

function step(int a): int {
    int r = a;
    for (int i = 0; i < 40; i++) {
        if (r % 7 == 3) { r = r + 2; } else { r = r + 1; }
        if (r > 1000000) { r = 0; }
    }
    return 100;
}

function async slow(int a): Promise<Int> { return new Int(step(a)); }

@EntryPoint
class App {
    public static function main(string[] args): void {
        for (int round = 0; round < 2; round++) {
            StepFn f = a -> step(a);
            print("lambdas " + CallUser::apply(f, 2000) + " " + CallUser::lambdas(2000) + " " +
                  App::apply(CallUser::make(), 2000) + " " + App::apply(f, 2000));
            print("second " + SecondUser::steps(2000) + " " + App::steps(2000) + " " + SecondUser::steps(2000));
            App::awaits();
        }
    }

    public static function apply(StepFn f, int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + f.apply(i); }
        return sum;
    }

    public static function steps(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + step(i); }
        return sum;
    }

    public static function async awaited(int n): Promise<Int> {
        int sum = 0;
        for (int i = 0; i < n; i++) {
            Int v = await slow(i);
            sum = sum + v.getValue();
        }
        return new Int(sum);
    }

    public static function async awaits(): Promise<Int> {
        Int own = await App::awaited(500);
        Int library = await CallUser::awaited(500);
        print("async " + own.getValue() + " " + library.getValue());
        return own;
    }
}
