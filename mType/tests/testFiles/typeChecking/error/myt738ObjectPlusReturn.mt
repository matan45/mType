// MYT-738: the text was returned as an int.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
function broken(Point q): int { return q + 1; }
print(broken(p));
