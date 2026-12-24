// MYT-738: the text had no type.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
int x = p + 1;
print(x);
