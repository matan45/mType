// MYT-738: a bool beside an object is a part of a text.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
bool x = p + true;
print(x);
