function f(int n): string {
    while (true) {
        if (n > 1) { return "big"; }
        if (n < 0) { break; }
        n = n + 1;
    }
}
print(f(5));
