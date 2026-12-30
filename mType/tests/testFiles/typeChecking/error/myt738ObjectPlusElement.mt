// MYT-738: the text was stored in an int array.
class Point {
    public int x = 1;
    public constructor() {}
}
Point p = new Point();
int[] all = [1, 2];
all[0] = p + 1;
print(all[0]);
