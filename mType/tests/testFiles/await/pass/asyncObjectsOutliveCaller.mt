// The caller of a waiting function returns, and others reuse its place on the
// stacks: the receiver, the arguments, a local and what a lambda captured are
// still the function's own.
import { Int } from "../../lib/primitives/Int.mt";

interface Later { function async run(): Promise<Int>; }

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function async sumLater(Point other): Promise<Int> {
        Point local = new Point(this.x * 100, other.x * 100);
        await delay(1);
        return this.x + this.y + other.x + other.y + local.x + local.y;
    }
}

function async sumOf(Point a, int[] numbers): Promise<Int> {
    Point local = new Point(numbers[0], numbers[1]);
    int before = local.x + local.y;
    await delay(1);
    return before * 1000 + a.x + a.y + local.x + local.y;
}

function startMethod(int n): Promise<Int> {
    Point p = new Point(n, n + 1);
    return p.sumLater(new Point(n + 2, n + 3));
}

function startFunction(int n): Promise<Int> {
    Point p = new Point(n, n + 1);
    int[] numbers = [n + 2, n + 3];
    return sumOf(p, numbers);
}

function startLambda(int n): Promise<Int> {
    Point p = new Point(n, n + 1);
    Later later = async () -> { int before = p.x; await delay(1); return before * 1000 + p.x + p.y; };
    return later.run();
}

function overwrite(int depth): int {
    Point a = new Point(-depth, -depth);
    Point b = new Point(-1, -1);
    if (depth == 0) { return a.x + b.y; }
    return overwrite(depth - 1) + a.x + b.y;
}

function async main(): Promise<void> {
    Promise<Int>[] calls = new Promise<Int>[60];
    for (int i = 0; i < 20; i++) {
        calls[i * 3] = startMethod(i);
        calls[i * 3 + 1] = startFunction(i);
        calls[i * 3 + 2] = startLambda(i);
        overwrite(10);
    }
    int below = overwrite(30);
    int wrong = 0;
    for (int i = 0; i < 20; i++) {
        int m = (await calls[i * 3]).getValue();
        int f = (await calls[i * 3 + 1]).getValue();
        int l = (await calls[i * 3 + 2]).getValue();
        if (m != i * 4 + 6 + i * 100 + (i + 2) * 100) { wrong++; }
        if (f != (2 * i + 5) * 1000 + 4 * i + 6) { wrong++; }
        if (l != i * 1000 + 2 * i + 1) { wrong++; }
        overwrite(5);
    }
    print("wrong " + wrong + ", below " + below);
}

main();
