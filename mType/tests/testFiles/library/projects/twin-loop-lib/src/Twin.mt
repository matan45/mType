// MYT-718: compiles to the same instructions as the program's AppTwin
// (same-name-consumer/src/TwinLoop.mt) but for the constant, so both loops are
// at one offset, each in its own program.
class LibTwin {
    public static function run(int n): int {
        int sum = 0;
        for (int i = 0; i < n; i++) { sum = sum + 1; }
        return sum;
    }
}
