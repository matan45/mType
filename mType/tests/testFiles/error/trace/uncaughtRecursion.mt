// MYT-743: as uncaughtDivision, below calls of a function by itself. The
// report shortens a long trace, so it says how many calls it leaves out.
function sumTo(int n, int divisor): int {
    if (n == 0) { return 10 / divisor; }
    return n + sumTo(n - 1, divisor);
}
int total = 0;
for (int i = 0; i < 200; i++) { total = total + sumTo(8, 1); }
print(total);
print(sumTo(40, 0));
