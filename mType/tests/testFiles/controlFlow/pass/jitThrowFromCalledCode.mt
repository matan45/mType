// MYT-754: compiled code stops at a call that throws. After a constructor that
// threw it ran on, and a function that calls itself took the failed call's
// result for a false one.
import * from "../../lib/exceptions/Exception.mt";

class Checked
{
    public int value;

    public constructor(int value)
    {
        if (value == 500)
        {
            throw new Exception("refused " + value);
        }
        this.value = value;
    }
}

value class Even
{
    public int half;

    public constructor(int number)
    {
        if (number % 2 != 0)
        {
            throw new Exception("odd " + number);
        }
        this.half = number / 2;
    }
}

class Counter
{
    public static int total = 0;
    public int count = 0;
    public int[] cells = new int[2];
}

int global = 0;

function step(Counter counter, int i): void
{
    Checked checked = new Checked(i);
    counter.count = counter.count + 1;
    counter.cells[0] = counter.cells[0] + 1;
    Counter::total = Counter::total + 1;
    global = global + 1;
}

function half(int number): int
{
    global = global + 1;
    Even even = new Even(number);
    global = global + 1000;
    return even.half;
}

function fails(int n): bool
{
    if (n < 1)
    {
        throw new Exception("bottom");
    }
    return true;
}

function descend(int n): bool
{
    if (n <= 0)
    {
        return fails(n);
    }
    int tries = 0;
    while (!descend(n - 1))
    {
        tries = tries + 1;  // without end, when the failed call counts as false
    }
    return true;
}

function messageOf(int n): string
{
    try
    {
        descend(n);
        return "none";
    }
    catch (Exception e)
    {
        return e.getMessage();
    }
}

Counter counter = new Counter();
try
{
    for (int i = 0; i < 1000; i++)
    {
        step(counter, i);
    }
}
catch (Exception e)
{
    print("caught " + e.getMessage());
}
print(counter.count + " " + counter.cells[0] + " " + Counter::total + " " + global);

global = 0;
int halves = 0;
int odd = 0;
for (int i = 0; i < 600; i++)
{
    try
    {
        halves = halves + half(i);
    }
    catch (Exception e)
    {
        odd = odd + 1;
    }
}
print(halves + " " + odd + " " + global);

string last = "";
for (int i = 0; i < 300; i++)
{
    last = messageOf(3);
}
print(last);
