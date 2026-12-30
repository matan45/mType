// MYT-738: a branch with calls in a loop that is compiled while it runs. The
// condition is read from a field, the branch makes three calls, or it calls a
// void function that has a loop of its own.
class Unit
{
    public bool selected;
    public int hits = 0;

    public constructor(bool selected)
    {
        this.selected = selected;
    }

    public function hit(int amount): void
    {
        this.hits = (this.hits + amount) % 1009;
    }
}

function increment(int x): int { return x + 1; }
function scale(int x): int { return x * 3 % 1009; }
function shift(int x): int { return x - 2; }

int[] row = new int[8];

function fill(int value): void
{
    for (int i = 0; i < row.length; i++)
    {
        row[i] = row[i] + value;
    }
}

function onlySelected(Unit first, Unit second): int
{
    for (int i = 0; i < 2000; i++)
    {
        if (first.selected)
        {
            first.hit(i);
        }
        if (second.selected)
        {
            second.hit(i);
        }
        if (i % 500 == 0)
        {
            second.selected = !second.selected;
        }
    }
    return first.hits * 10000 + second.hits;
}

function threeCalls(int n): int
{
    int t = 0;
    for (int i = 0; i < n; i++)
    {
        if (i % 3 != 0)
        {
            t = increment(t);
            t = scale(t);
            t = shift(t);
        }
        else
        {
            t = t + 1;
        }
    }
    return t;
}

function voidCallee(int n): int
{
    int skipped = 0;
    for (int i = 0; i < n; i++)
    {
        if (i % 4 == 1)
        {
            fill(i % 5);
        }
        else
        {
            skipped = skipped + 1;
        }
    }
    return skipped;
}

print(onlySelected(new Unit(true), new Unit(false)));
print(threeCalls(2500));
print(voidCallee(2000));
print(row[0] + " " + row[7]);
