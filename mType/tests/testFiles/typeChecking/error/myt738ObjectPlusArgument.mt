// MYT-738: the text reached a float parameter.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
function twice(float x): float { return x * 2.0; }
print(twice(p + 1.5));
