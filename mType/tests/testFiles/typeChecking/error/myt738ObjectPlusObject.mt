// MYT-738: the text of two objects had no type.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
int x = p + p;
print(x);
