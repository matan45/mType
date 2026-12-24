function f(int x): int {
    match (x) {
        case 1 -> { int n = 2; }
        case 2 -> { return n; }
        default -> { return 0; }
    }
    return -1;
}
print(f(2));
