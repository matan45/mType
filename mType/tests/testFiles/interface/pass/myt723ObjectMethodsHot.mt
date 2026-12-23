import * from "../../lib/primitives/String.mt";
// MYT-723: the same call sites hot, with class and lambda receivers (IC, JIT, OSR).
interface Task { function run(): int; }
class Fixed implements Task {
    private int n;
    public constructor(int n) { this.n = n; }
    public function run(): int { return this.n; }
    public function toString(): string { return "F" + this.n; }
    public function hashCode(): int { return this.n; }
}

function probe(Task t, Task other): int {
    int score = t.toString().length();
    if (t.equals(other)) { score = score + 100; }
    if (t.hashCode() == other.hashCode()) { score = score + 1000; }
    return score + t.run();
}

Task fixed = new Fixed(3);
Task lambda = () -> 4;
int total = 0;
for (int i = 0; i < 20000; i++) {
    Task t = i % 2 == 0 ? fixed : lambda;
    total = total + probe(t, t) + probe(t, fixed);
    int[] numbers = new int[2];
    if (numbers.equals(numbers) && numbers.toString() == "int[2]") { total = total + 1; }
}
print(total);
