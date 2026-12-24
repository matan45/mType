function f(int x): int {
    switch (x) {
        case 1: int n = 2; break;
        case 2: return n;
    }
    return -1;
}
print(f(2));
