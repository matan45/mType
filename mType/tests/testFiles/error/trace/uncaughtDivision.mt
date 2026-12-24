// MYT-743: an error that no script can catch, raised in a callee that is
// inlined into a compiled one: the report names both calls.
class Div {
    public static function by(int a, int b): int { return a / b; }
    public static function halved(int a, int b): int { return Div::by(a, b) / 2; }
}
function mean(int sum, int count): int { int r = Div::halved(sum, count); return r + 1; }

int total = 0;
for (int i = 0; i < 200; i++) { total = total + mean(i, 5); }
print(total);
print(mean(total, 0));
