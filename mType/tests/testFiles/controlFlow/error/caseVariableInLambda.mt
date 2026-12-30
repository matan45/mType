interface Task { function run(): int; }
function f(int x): int {
    switch (x) {
        case 1: int n = 2; break;
        case 2:
            Task t = () -> n + 1;
            return t.run();
    }
    return -1;
}
print(f(2));
