// MYT-569: for-each over arrays must not depend on the stdlib.
//
// This file imports nothing, so ArrayIteratorHelper (defined in
// lib/stream/StreamImpl.mt) is never registered. The compiler lowers every
// array-typed for-each source to an index loop (ARRAY_LENGTH / ARRAY_GET in
// ControlFlowCompiler_ForEach.cpp). If any shape below ever reached
// GET_ITERATOR instead, the runtime would throw "ArrayIteratorHelper class
// not found - required for array iteration". Each shape is one array-source
// form the compiler must recognise; allShapes() runs 200 times so the JIT
// compiles the loops too.

class Point {
    private int x;

    constructor(int x) {
        this.x = x;
    }

    public function getX(): int {
        return this.x;
    }
}

class Bag {
    private int[] items;

    constructor() {
        this.items = [4, 5, 6];
    }

    public function sumField(): int {
        int sum = 0;
        for (int v : this.items) {
            sum = sum + v;
        }
        return sum;
    }

    public function getItems(): int[] {
        return this.items;
    }

    // A user method named toArray() returning an array.
    public function toArray(): int[] {
        return this.items;
    }
}

class Counter<T> {
    constructor() {
    }

    public function count(T[] items): int {
        int n = 0;
        for (T item : items) {
            n = n + 1;
        }
        return n;
    }
}

function makeArray(): int[] {
    return [5, 10, 15];
}

function sumParameter(int[] xs): int {
    int sum = 0;
    for (int v : xs) {
        sum = sum + v;
    }
    return sum;
}

function shapeLocal(): int {
    int[] a = [1, 2, 3];
    int sum = 0;
    for (int v : a) {
        sum = sum + v;
    }
    return sum;
}

function shapeParameter(): int {
    int[] a = [1, 2, 3];
    return sumParameter(a);
}

function shapeField(): int {
    Bag bag = new Bag();
    return bag.sumField();
}

function shapeFunctionReturn(): int {
    int sum = 0;
    for (int v : makeArray()) {
        sum = sum + v;
    }
    return sum;
}

function shapeMethodReturn(): int {
    Bag bag = new Bag();
    int sum = 0;
    for (int v : bag.getItems()) {
        sum = sum + v;
    }
    return sum;
}

function shapeToArray(): int {
    Bag bag = new Bag();
    int sum = 0;
    for (int v : bag.toArray()) {
        sum = sum + v;
    }
    return sum;
}

function shapeIndexAccess(): int {
    int[][] grid = [[1, 2], [3, 4]];
    int sum = 0;
    for (int v : grid[1]) {
        sum = sum + v;
    }
    return sum;
}

function shapeRows(): int {
    // Outer loop only: iterating `row` itself is the MYT-350 canary.
    int[][] grid = [[1, 2], [3, 4]];
    int rows = 0;
    for (int[] row : grid) {
        rows = rows + 1;
    }
    return rows;
}

function shapeLiteral(): int {
    int sum = 0;
    for (int v : [100, 200]) {
        sum = sum + v;
    }
    return sum;
}

function shapeClassArray(): int {
    Point[] points = new Point[3];
    points[0] = new Point(1);
    points[1] = new Point(2);
    points[2] = new Point(3);
    int sum = 0;
    for (Point p : points) {
        sum = sum + p.getX();
    }
    return sum;
}

function shapeGenericArray(): int {
    Point[] points = new Point[3];
    points[0] = new Point(1);
    points[1] = new Point(2);
    points[2] = new Point(3);
    Counter<Point> counter = new Counter<Point>();
    return counter.count(points);
}

function shapeEmpty(): int {
    int[] empty = new int[0];
    int n = 0;
    for (int v : empty) {
        n = n + 1;
    }
    return n;
}

function allShapes(): int {
    return shapeLocal() + shapeParameter() + shapeField()
        + shapeFunctionReturn() + shapeMethodReturn() + shapeToArray()
        + shapeIndexAccess() + shapeRows() + shapeLiteral()
        + shapeClassArray() + shapeGenericArray() + shapeEmpty();
}

function main(): void {
    print("local=" + shapeLocal());
    print("parameter=" + shapeParameter());
    print("field=" + shapeField());
    print("functionReturn=" + shapeFunctionReturn());
    print("methodReturn=" + shapeMethodReturn());
    print("toArray=" + shapeToArray());
    print("indexAccess=" + shapeIndexAccess());
    print("rows=" + shapeRows());
    print("literal=" + shapeLiteral());
    print("classArray=" + shapeClassArray());
    print("genericArray=" + shapeGenericArray());
    print("empty=" + shapeEmpty());

    int hot = 0;
    for (int i = 0; i < 200; i = i + 1) {
        hot = hot + allShapes();
    }
    print("hot=" + hot);
}

main();

// Expected output:
// local=6
// parameter=6
// field=15
// functionReturn=30
// methodReturn=15
// toArray=15
// indexAccess=7
// rows=2
// literal=300
// classArray=6
// genericArray=3
// empty=0
// hot=81000
