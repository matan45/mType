// MYT-738: `+=` makes the same text.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
float x = 1.5;
x += p;
print(x);
