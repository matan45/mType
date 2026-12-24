// MYT-743: as uncaughtDivision, in a loop that was compiled while it ran.
class Div {
    public static function rest(int a, int b): int { return a % b; }
}
function sum(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        sum = sum + Div::rest(i, 60000 - i) + 1;
    }
    return sum;
}
print(sum(50000));
print(sum(70000));
