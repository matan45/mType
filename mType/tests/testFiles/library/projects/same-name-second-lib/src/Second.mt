// MYT-718: a library that calls the functions of another library, which the
// program (same-name-consumer) declares too.
import lib "SameNameLib";

class SecondUser {
    public static function calls(): string { return helper(1) + ", " + kind("a"); }
}
