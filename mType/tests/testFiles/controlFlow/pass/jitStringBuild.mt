// MYT-738: a chain of `+` with a string in it (STRING_BUILD) is compiled, with
// the interpreter's text for every kind of operand. A function or loop with one
// used to stay in the interpreter.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Tag
{
    public int id;
    public static int calls = 0;

    public constructor(int id)
    {
        this.id = id;
    }

    // Another chain, inside the one that asks for this text.
    @Override
    public function toString(): string
    {
        Tag::calls++;
        return "<" + this.id + ":" + Tag::calls % 3 + ">";
    }
}

class Plain
{
    public int id = 4;
    public constructor() {}
}

value class Point
{
    public int x;
    public float y;

    public constructor(int x, float y)
    {
        this.x = x;
        this.y = y;
    }

    @Override
    public function toString(): string
    {
        return "(" + this.x + ", " + this.y + ")";
    }
}

// Its toString() throws for every `period`th object.
class Fragile
{
    private int id;
    private int period;

    public constructor(int id, int period)
    {
        this.id = id;
        this.period = period;
    }

    @Override
    public function toString(): string
    {
        if (this.id % this.period == 0)
        {
            throw new Exception("fragile " + this.id + "/" + this.period);
        }
        return "f" + this.id;
    }
}

class Holder<T>
{
    private T held;

    public constructor(T held)
    {
        this.held = held;
    }

    public function show(string label): string
    {
        return label + "[" + this.held + "]";
    }
}

function hash(int seed, string text): int
{
    return (seed * 31 + text.length() * 7 + text.hashCode() % 1009) % 1000003;
}

function numbers(int i, float f, bool b): string
{
    return "i=" + i + " f=" + f + " b=" + b + " -" + (0 - i) + " " + f * 2.0 + " " + (i > 5) + " " + (i + 1);
}

function objects(int i, Tag? tag, Point p, int[] numbers): string
{
    Plain plain = new Plain();
    return tag + " " + p + " " + numbers + " " + plain + " " + null + " " + (i % 3 == 0 ? null : tag);
}

function boxes(Int i, Float f, Bool b, String s, Int? none): string
{
    return i + "|" + f + "|" + b + "|" + s + "|" + none;
}

// Small enough to be compiled into its callers.
function pair(int a, string b): string
{
    return "{" + a + "," + b + "}";
}

function nested(int i): string
{
    return "<" + pair(i, "a" + i + "b") + (i % 2 == 0 ? "even" + i + "!" : pair(1, "odd")) + ">";
}

function manyParts(int i, float f, string s): string
{
    return s + i + s + f + s + i + s + f + s + i + s + f + s + i + s + f + s + i + s + f
        + s + i + s + f + s + i + s + f + s + i + s + f + s + i + s + f + s + i + s + f + "end";
}

function risky(int i): string
{
    string before = "none";
    try
    {
        before = "start " + i + "!";
        return "r" + new Fragile(i, 7) + "," + i + "," + new Fragile(i, 50);
    }
    catch (Exception e)
    {
        return before + " caught " + e.getMessage() + ".";
    }
}

// Throws out of compiled code: the operands that lie on the stack are dropped.
function throws(int i, Tag tag): string
{
    return "t" + tag + i + new Fragile(i, 11) + tag;
}

int sum = 0;
int[] three = [1, 2, 3];
Tag shared = new Tag(9);
for (int i = 0; i < 900; i++)
{
    three[1] = i;
    sum = hash(sum, numbers(i, i * 0.25, i % 2 == 0));
    sum = hash(sum, objects(i, i % 4 == 0 ? null : new Tag(i), new Point(i, 0.5), three));
    sum = hash(sum, boxes(new Int(i), new Float(i * 0.5), new Bool(i % 3 == 0), new String("s"), i % 2 == 0 ? null : new Int(i)));
    sum = hash(sum, nested(i));
    sum = hash(sum, manyParts(i, i * 0.5, "-"));
    sum = hash(sum, risky(i));
    sum = hash(sum, new Holder<Int>(new Int(i)).show("int") + new Holder<Tag>(shared).show("tag"));
}
print(sum + " " + Tag::calls);
print(numbers(7, 1.5, true));
print(objects(3, new Tag(3), new Point(1, 2.5), three));
print(boxes(new Int(1), new Float(2.5), new Bool(true), new String("text"), null));
print(nested(2) + nested(3));
print(manyParts(1, 0.5, "."));
print(risky(7) + risky(8) + risky(50));

int caught = 0;
string last = "";
for (int i = 0; i < 400; i++)
{
    try
    {
        last = "loop " + i + " " + throws(i, shared) + " " + (i * 0.5);
        sum = hash(sum, last);
    }
    catch (Exception e)
    {
        caught++;
        sum = hash(sum, last + i + e.getMessage());
    }
}
print(sum + " " + caught + " " + last);

// A loop in a function, compiled while it runs, that builds on its own result.
function grow(int n): string
{
    string text = "";
    float half = 0.0;
    for (int i = 0; i < n; i++)
    {
        half = half + 0.5;
        text = (i % 100 == 0 ? "" : text) + i % 10 + "/" + half + (half > 700.0) + ";";
    }
    return text;
}
string grown = grow(2000);
print(hash(0, grown) + " " + grow(3));
