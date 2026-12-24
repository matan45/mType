// MYT-738: a loop with a throw is compiled while it runs. The handler outside the
// loop sees the values that the locals had at the throw.
import * from "../../lib/exceptions/Exception.mt";

int caught = 0;

function sumUntilThrow(int n): int
{
    int sum = 0;
    float half = 0.5;
    bool odd = false;
    string note = "";
    try
    {
        for (int i = 0; i < n; i++)
        {
            sum = sum + i;
            half = half + 0.5;
            odd = !odd;
            if (i == n - 1)
            {
                note = "at " + i;
                throw new Exception("stop " + sum);
            }
        }
    }
    catch (Exception e)
    {
        caught = caught + 1;
        print(e.getMessage() + " | " + sum + " " + half + " " + odd + " " + note);
    }
    finally
    {
        sum = sum + 1;
    }
    return sum;
}

function neverCaughtHere(int n): int
{
    int sum = 0;
    for (int i = 0; i < n; i++)
    {
        sum = sum + i;
        if (sum > 1000000)
        {
            throw new Exception("too much: " + sum);
        }
    }
    return sum;
}

print(sumUntilThrow(2000));
print(sumUntilThrow(1501));
print(sumUntilThrow(3));
print(caught);
print(neverCaughtHere(1000));
try
{
    print(neverCaughtHere(3000));
}
catch (Exception e)
{
    print(e.getMessage());
}
