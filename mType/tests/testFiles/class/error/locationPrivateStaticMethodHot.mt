class Box { public constructor() {} private static function hidden(): int { return 1; } public static function open(): int { return 1; } }
function sum(int times): int {
    int s = 0;
    for (int i = 0; i < times; i++) {
        if (i < 4000) { s += Box::open(); }
        else {
            s += Box::hidden(); // here
        }
    }
    return s;
}
print(sum(5000));
