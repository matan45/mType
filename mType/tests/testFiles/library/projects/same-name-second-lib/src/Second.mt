// MYT-718: a library that calls the functions of another library, which the
// program (same-name-consumer) declares too.
import lib "SameNameLib";

class SecondUser {
    public static function calls(): string { return helper(1) + ", " + kind("a"); }

    public static function steps(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + step(i); }
        return sum;
    }
}
