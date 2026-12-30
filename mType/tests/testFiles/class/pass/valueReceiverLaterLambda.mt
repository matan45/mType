// MYT-750: the value object that a method runs on is read after the arguments
// of the call, also when the lambda that changes it stands later in the loop.
interface Step { function run(): int; }

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
    public function plus(int n): int { return this.x + n; }
    public function move(int n): void { this.x = this.x + n; }
}

function replaced(): void {
    Point p = new Point(1);
    Step step = () -> 1;
    for (int i = 0; i < 3; i++) {
        print(p.plus(step.run()));
        step = () -> { p = new Point(p.x + 100); return 1; };
    }
}
replaced();

function fieldAssigned(): void {
    Point p = new Point(1);
    Step step = () -> 1;
    for (int i = 0; i < 3; i++) {
        print(p.plus(step.run()));
        step = () -> { p.x = p.x + 100; return 1; };
    }
}
fieldAssigned();

function methodCalled(): void {
    Point p = new Point(1);
    Step step = () -> 1;
    int i = 0;
    while (i < 3) {
        i++;
        print(p.plus(step.run()));
        step = () -> { p.move(100); return 1; };
    }
}
methodCalled();

// The same inside a lambda.
interface Task { function run(): void; }
Task task = () -> {
    Point p = new Point(1);
    Step step = () -> 1;
    for (int i = 0; i < 3; i++) {
        print(p.plus(step.run()));
        step = () -> { p = new Point(p.x + 100); return 1; };
    }
};
task.run();

// A lambda that only reads the point.
function onlyRead(): int {
    Point p = new Point(1);
    Step step = () -> 1;
    int total = 0;
    for (int i = 0; i < 300; i++) {
        total += p.plus(step.run());
        step = () -> p.x;
    }
    return total;
}
print(onlyRead());
