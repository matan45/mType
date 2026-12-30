function f(int x, bool c): int {
    switch (x) {
        case 1: int n = 2; return n;
        case 2:
            if (c) { n = 3; }
            return n;
    }
    return -1;
}
print(f(2, true));
