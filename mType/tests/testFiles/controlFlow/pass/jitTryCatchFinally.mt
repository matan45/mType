// MYT-754: functions with a try statement are compiled. A handler sees the
// variables as they were at the throw, and nothing of the expression that threw.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/String.mt";

class LowError extends Exception
{
    public constructor(string message) : super(message) {}
}

class LowestError extends LowError
{
    public constructor(string message) : super(message) {}
}

class OtherError extends Exception
{
    public constructor(string message, Exception? cause) : super(message, cause) {}
}

class Point
{
    public int x;

    public constructor(int x)
    {
        this.x = x;
    }
}

value class Pair
{
    public int left;
    public int right;

    public constructor(int left, int right)
    {
        this.left = left;
        this.right = right;
    }
}

class Account
{
    public int amount = 5;

    public function take(int k): int
    {
        if (k > this.amount)
        {
            throw new LowError("only " + this.amount);
        }
        this.amount = this.amount - k;
        return this.amount;
    }
}

function fail(int kind): int
{
    if (kind == 1) { throw new LowestError("lowest"); }
    if (kind == 2) { throw new LowError("low"); }
    if (kind == 3) { throw new OtherError("other", null); }
    if (kind == 4) { throw new Exception("any"); }
    return kind;
}

// Several catches; the first that fits runs, the rest and the outer one do not.
function whichCatch(int kind): string
{
    string way = "";
    try
    {
        try
        {
            way = way + "a";
            fail(kind);
            way = way + "b";
        }
        catch (LowestError e) { way = way + "[1 " + e.getMessage() + "]"; }
        catch (LowError e) { way = way + "[2 " + e.getMessage() + "]"; }
        catch (OtherError e) { way = way + "[3 " + e.getMessage() + "]"; throw e; }
        finally { way = way + "f"; }
        way = way + "c";
    }
    catch (Exception e) { way = way + "{" + e.getMessage() + "}"; }
    return way;
}

// The call that throws is in the middle of an expression with operands before it.
function operandsBefore(int a, int kind): int
{
    int result = 1000;
    try
    {
        result = a * 100 + (a + 1) * (a + fail(kind)) + a;
    }
    catch (Exception e)
    {
        result = result + a;
    }
    return result;
}

function firstAndLast(int kind): int
{
    int state = 0;
    try { fail(kind); state = 1; } catch (Exception e) { state = state + 10; }
    try { state = state + 1; fail(kind); } catch (Exception e) { state = state + 100; }
    return state;
}

function throwInFinally(int kind): string
{
    try
    {
        try { fail(kind); return "returned"; }
        finally { if (kind % 2 == 1) { throw new OtherError("from finally", null); } }
    }
    catch (LowError e) { return "low " + e.getMessage(); }
    catch (Exception e) { return "caught " + e.getMessage(); }
}

function returnInFinally(int kind): int
{
    try { return fail(kind) + 50; }
    finally { return 7; }
}

function breakInFinally(int rounds): int
{
    int sum = 0;
    for (int i = 0; i < rounds; i++)
    {
        try { sum = sum + fail(i % 5); }
        finally { if (i % 5 == 3) { break; } sum = sum + 100; if (i % 5 != 0) { continue; } }
        sum = sum + 1000;
    }
    return sum;
}

// No way leaves this finally block at its end.
function emptyFinally(int n): int
{
    try { if (n % 5 == 0) { return 1; } return n; } finally { }
}

function throwInCatch(int kind): string
{
    try
    {
        try { fail(kind); return "none"; }
        catch (LowError e) { throw new OtherError("again " + e.getMessage(), e); }
    }
    catch (OtherError e) { return e.getMessage() + " " + (e.getCause() != null); }
    catch (Exception e) { return "not again " + e.getMessage(); }
}

// Objects that live on the frame, and value objects, before and after a throw.
function objects(int rounds, int bad): int
{
    int sum = 0;
    Pair kept = new Pair(3, 4);
    for (int i = 0; i < rounds; i++)
    {
        Point outer = new Point(i);
        try
        {
            Point inner = new Point(i * 2);
            Pair pair = new Pair(inner.x, outer.x);
            if (i == bad) { throw new Exception("bad"); }
            Point last = new Point(i * 3);
            sum = sum + pair.left + pair.right + last.x;
        }
        catch (Exception e)
        {
            Point spare = new Point(500);
            sum = sum + spare.x + outer.x + kept.right;
        }
        sum = sum + kept.left;
    }
    return sum;
}

function methods(int k): int
{
    Account account = new Account();
    int left = 0;
    try { left = account.take(2); left = account.take(k); }
    catch (LowError e) { return -account.amount - left * 10; }
    return left;
}

function deep(int n): int
{
    if (n == 0) { return fail(4); }
    try { return deep(n - 1); }
    finally { }
}

function everything(int round): string
{
    string all = "";
    for (int kind = 0; kind < 5; kind++)
    {
        all = all + whichCatch(kind) + " " + operandsBefore(3, kind) + " " + firstAndLast(kind) + " "
            + throwInFinally(kind) + " " + returnInFinally(kind) + " " + throwInCatch(kind) + "\n";
    }
    all = all + breakInFinally(4) + " " + emptyFinally(10) + emptyFinally(12) + " " + objects(5, 2) + " " + objects(5, 9)
        + " " + methods(1) + " " + methods(9);
    try { deep(4); }
    catch (Exception e) { all = all + " " + e.getMessage(); }
    return all;
}

string first = everything(0);
int same = 0;
for (int round = 0; round < 300; round++)
{
    if (everything(round) == first) { same = same + 1; }
}
print(first);
print(same);
