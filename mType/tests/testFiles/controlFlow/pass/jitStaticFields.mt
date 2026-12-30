// MYT-738: static fields are read and written in compiled code, with the
// interpreter's rules: private and protected access, inherited fields, a value
// object that is copied, a store made by reflection, a store of null.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";

value class Point
{
    public int x;

    public constructor(int x)
    {
        this.x = x;
    }

    public function move(int by): void
    {
        this.x = this.x + by;
    }
}

class Node
{
    public int id;

    public constructor(int id)
    {
        this.id = id;
    }
}

class Base
{
    protected static int calls = 0;
    private static string log = "";
    public static final int LIMIT = 40;
    public static float ratio = 0.5;
    public static bool on = true;
    public static Point origin = new Point(1);
    public static Node? last = null;
    public static int[] table = [1, 2, 3, 4];

    public static function note(int i): int
    {
        Base::log = Base::log + i % 10;
        if (Base::log.length() > 12)
        {
            Base::log = "";
        }
        return Base::log.length();
    }

    public static function getLog(): string
    {
        return Base::log;
    }
}

class Derived extends Base
{
    public static function call(): int
    {
        Derived::calls = Derived::calls + 1;
        return Base::calls;
    }
}

function everyKind(int i): int
{
    int result = Base::note(i) + Derived::call() % 7;
    if (Base::on && i % 3 != 0)
    {
        Base::ratio = Base::ratio * 1.0 + 0.25;
    }
    else
    {
        Base::ratio += 1;
    }
    Base::on = !Base::on || i % 5 == 0;
    Base::table[i % 4]++;
    Base::table[Base::table[0] % 4] += Base::LIMIT;
    Point mine = Base::origin;
    mine.move(i);
    Base::origin.move(1);
    Base::last = i % 4 == 0 ? null : new Node(i);
    Node? last = Base::last;
    return result + mine.x + Base::origin.x + (last == null ? -1 : last.id) + Base::table.length;
}

// A compiled function.
int sum = 0;
for (int i = 0; i < 700; i++)
{
    sum = (sum + everyKind(i)) % 1000003;
}
print(sum);
print(Base::getLog() + " " + Base::ratio + " " + Base::on + " " + Base::origin.x);
print(Base::table[0] + " " + Base::table[1] + " " + Base::table[2] + " " + Base::table[3]);

// A loop of the script, compiled while it runs.
for (int i = 0; i < 1500; i++)
{
    Base::ratio = i * 0.5;
    Base::on = i % 2 == 0;
    if (Base::on)
    {
        Base::last = new Node(i);
    }
    if (i > Base::LIMIT)
    {
        Base::table[1] = i;
    }
}
print(Base::ratio + " " + Base::on + " " + Base::last?.id + " " + Base::table[1]);

// A store through reflection is seen by compiled code.
class Settings
{
    public static int step = 1;
}

Field step = Class::forName("Settings").getField("step");

function advance(int start): int
{
    return start + Settings::step;
}

int at = 0;
for (int i = 0; i < 1000; i++)
{
    if (i % 250 == 249)
    {
        step.set(null, new Int(i));
    }
    at = advance(at);
}
print(at + " " + Settings::step);
