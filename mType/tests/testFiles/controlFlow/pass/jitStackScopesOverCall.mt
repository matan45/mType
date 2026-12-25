// MYT-754: a compiled function called by interpreted code runs in the frame of
// its caller, and the blocks of both that hold objects on the frame count
// together. Past eight of them the objects of the caller were given back too
// early.
class Point
{
    public int x;
    public int y;

    public constructor(int x, int y)
    {
        this.x = x;
        this.y = y;
    }
}

function callee(int n): int
{
    int sum = 0;
    for (int a = 0; a < 2; a++)
    {
        Point first = new Point(a, n);
        for (int b = 0; b < 2; b++)
        {
            Point second = new Point(b, first.y);
            for (int c = 0; c < 2; c++)
            {
                Point third = new Point(c, second.y);
                for (int d = 0; d < 2; d++)
                {
                    Point fourth = new Point(d, third.y);
                    if (fourth.x == 1)
                    {
                        Point fifth = new Point(first.x + second.x, fourth.y);
                        sum = sum + fifth.x + fifth.y;
                    }
                }
            }
        }
    }
    return sum;
}

function caller(int n): int
{
    int sum = 0;
    for (int a = 0; a < 2; a++)
    {
        Point first = new Point(a + 1, n);
        for (int b = 0; b < 2; b++)
        {
            Point second = new Point(b + 1, n);
            for (int c = 0; c < 2; c++)
            {
                Point third = new Point(c + 1, n);
                if (c == 1)
                {
                    Point fourth = new Point(7, n);
                    sum = sum + callee(n);
                    Point fifth = new Point(1000, n);
                    sum = sum + fourth.x + third.x + second.x + first.x + fifth.x;
                }
                Point sixth = new Point(5000, n);
                sum = sum + third.x + sixth.x - third.y;
            }
            sum = sum + second.x;
        }
        sum = sum + first.x;
    }
    return sum;
}

int warm = 0;
for (int i = 0; i < 300; i++) { warm = warm + callee(i % 3); }
print(warm);
print(caller(4) + " " + caller(9));
