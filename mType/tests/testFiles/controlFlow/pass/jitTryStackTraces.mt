// MYT-754: an exception caught by compiled code names the calls and lines that
// one caught in the interpreter does.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/String.mt";

class Tank
{
    private int level = 3;

    public function drain(int by): int
    {
        if (by > this.level)
        {
            throw new Exception("empty");
        }
        return this.level - by;
    }
}

function pour(Tank tank, int by): int
{
    int rest = tank.drain(1);
    return rest + tank.drain(by);
}

function traceOf(int by): string
{
    Tank tank = new Tank();
    try
    {
        pour(tank, by);
        return "none";
    }
    catch (Exception e)
    {
        return e.getStackTrace();
    }
}

function rethrown(int by): string
{
    try
    {
        try { pour(new Tank(), by); }
        finally { by = by + 1; }
        return "none";
    }
    catch (Exception e)
    {
        return e.getStackTrace();
    }
}

// The trace without the directory of this file.
function places(string trace): string
{
    string file = "jitTryStackTraces.mt";
    string result = "";
    string rest = trace;
    int at = rest.indexOf(file);
    while (at >= 0)
    {
        string before = rest.substring(0, at);
        int open = before.indexOf("(");
        if (open >= 0) { result = result + before.substring(0, open) + "("; }
        rest = rest.substring(at + file.length(), rest.length() - at - file.length());
        int end = rest.indexOf("\n");
        if (end < 0) { end = rest.length(); }
        result = result + rest.substring(0, end);
        rest = rest.substring(end, rest.length() - end);
        at = rest.indexOf(file);
    }
    return result;
}

string first = "";
string firstAgain = "";
int same = 0;
for (int i = 0; i < 400; i++)
{
    string once = traceOf(9);
    string again = rethrown(9);
    if (i == 0)
    {
        first = once;
        firstAgain = again;
        print(places(first));
        print(places(firstAgain));
    }
    if (once == first && again == firstAgain && traceOf(2) == "none") { same = same + 1; }
}
print(same);
