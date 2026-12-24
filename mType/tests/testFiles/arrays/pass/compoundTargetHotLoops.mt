// The same targets in loops that are compiled to machine code.

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

class Counter {
    public static int all = 0;
    public int calls = 0;
    public int v = 0;
    public Point p = new Point(0);
    public int[] cells = [0, 0, 0, 0];

    public function me(): Counter { calls += 1; return this; }

    public function spin(int rounds): int {
        int read = 0;
        for (int n = 0; n < rounds; n++) {
            me().v += 2;
            me().p.x += 3;
            int i = n % 4;
            this.cells[i++] += n;
            read += (this.cells[i % 4] += 1);
            Counter::all += i;
        }
        return read;
    }
}

function elements(int[] a, float[] f, string[] s, int rounds): int {
    int i = 0;
    int last = 0;
    for (int n = 0; n < rounds; n++) {
        a[i++] += n;
        f[i % 2] += 1;
        last = (a[i] -= 1);
        if (n % 5000 == 0) {
            s[i--] += "x";
        } else {
            i--;
        }
    }
    return last + i;
}

function objects(Counter[] all, Point[] points, int rounds): int {
    int i = 0;
    for (int n = 0; n < rounds; n++) {
        all[i++].v += 1;
        points[i--].x += 2;
        all[i].v = (points[i++].x += 1);
        i = 0;
    }
    return all[0].v + points[1].x;
}

function rows(int[][] m, int rounds): int {
    int i = 0;
    for (int n = 0; n < rounds; n++) {
        m[i++][i--] += n % 3;
    }
    return m[0][1] + i;
}

int rounds = 20000;
Counter counter = new Counter();
print(counter.spin(rounds) + " " + counter.calls + " " + counter.v + " " + counter.p.x + " " + Counter::all);
print(counter.cells[0] + " " + counter.cells[1] + " " + counter.cells[2] + " " + counter.cells[3]);
int[] a = [0, 0];
float[] f = [0.0, 0.0];
string[] s = ["", ""];
print(elements(a, f, s, rounds) + " " + a[0] + " " + a[1] + " " + f[0] + " " + f[1] + " " + s[0] + "|" + s[1]);
Counter[] counters = [new Counter(), new Counter()];
Point[] points = [new Point(0), new Point(0)];
print(objects(counters, points, rounds) + " " + counters[0].v + " " + points[0].x + " " + points[1].x);
int[][] m = [[0, 0], [0, 0]];
print("" + rows(m, rounds));
