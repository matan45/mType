// MYT-633: `++` and `--` store to their operand, so it must be a variable, a
// field or an array element. A call result used to compile to `f() + 1`
// with nothing stored.
function five(): int { return 5; }
int x = five()++;
print(x);
