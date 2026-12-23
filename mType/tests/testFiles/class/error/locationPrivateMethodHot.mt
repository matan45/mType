class Box { public constructor() {} private function hidden(): int { return 1; } public function open(): int { return 1; } }
function sum(Box b, int times): int {
    int s = 0;
    for (int i = 0; i < times; i++) {
        if (i < 4000) { s += b.open(); }
        else {
            s += b.hidden(); // here
        }
    }
    return s;
}
print(sum(new Box(), 5000));
