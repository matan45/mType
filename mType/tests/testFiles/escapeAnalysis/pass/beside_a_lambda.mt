// A function that makes a lambda keeps its variables in a frame the lambda
// shares. An object that no lambda names may still live on the stack: the
// function reads it as before, and the shared frame never points to it.
interface Reader { function get(): int; }

class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

function beside(int n): Reader {
    int seen = n;
    Reader r = () -> seen;
    Point p = new Point(n + 1);
    seen = seen + p.x;
    p = new Point(n + 2);
    seen = seen + p.x;
    for (int i = 0; i < 2; i++) {
        Point q = new Point(i);
        q.x = q.x + 1;
        seen = seen + q.x;
        q = new Point(100);
        seen = seen + q.x;
    }
    return r;
}

print(beside(1).get());
int total = 0;
for (int i = 0; i < 3000; i++) { total = total + beside(i).get() - 3 * i; }
print(total);
