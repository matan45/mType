// MYT-754: a loop with a try in it, in a try, is compiled while it runs. What a
// handler assigns is there behind the loop.
import * from "../../lib/exceptions/Exception.mt";

class Skip extends Exception
{
    public constructor(string message) : super(message) {}
}

function check(int i): int
{
    if (i % 10 == 3) { throw new Skip("three"); }
    if (i == 2500) { throw new Exception("stop at " + i); }
    return i % 7;
}

int inner = 0;
int skipped = 0;
int lastBad = -1;
float half = 0.5;
string note = "";
bool odd = false;

try
{
    for (int i = 0; i < 4000; i++)
    {
        try
        {
            inner = inner + check(i);
            half = half + 0.5;
        }
        catch (Skip e)
        {
            skipped = skipped + 1;
            lastBad = i;
            odd = !odd;
            note = e.getMessage() + i;
        }
        finally
        {
            inner = inner + 1;
        }
    }
}
catch (Exception e)
{
    print(e.getMessage());
}
print(inner + " " + skipped + " " + lastBad + " " + half + " " + odd + " " + note);

// Every loop of three is entered while it runs, inside and outside of a try.
function threeDeep(int a, int b, int c): int
{
    int sum = 0;
    int bad = 0;
    for (int i = 0; i < a; i++)
    {
        try
        {
            for (int j = 0; j < b; j++)
            {
                int k = 0;
                try
                {
                    while (k < c)
                    {
                        k++;
                        if (k % 900 == 0 && j % 2 == 1) { throw new Skip("k"); }
                        sum = sum + k % 3;
                    }
                }
                catch (Skip e) { bad = bad + k; }
                if (j == b - 1 && i % 2 == 0) { throw new Exception("j"); }
            }
        }
        catch (Exception e) { sum = sum + 100000; }
        finally { bad = bad + 1; }
    }
    return sum * 10 + bad;
}
print(threeDeep(3, 4, 2000));
print(threeDeep(700, 2, 2));
print(threeDeep(2, 700, 2));

function leaveFromTry(int n): int
{
    int rounds = 0;
    while (true)
    {
        try
        {
            rounds++;
            if (rounds % 3 == 0) { continue; }
            if (rounds > n) { break; }
            if (rounds == 5000) { return -1; }
        }
        finally { rounds = rounds + 1; }
    }
    return rounds;
}
print(leaveFromTry(2000) + " " + leaveFromTry(9000));
