// MYT-738: a program looks a static field up once for its name. The class may be
// declared after the code that names the field, or inherit it, and the static
// initializers run in the order they had.

// Names a class that is declared further down.
function readLater(int i): int
{
    Later::reads = Later::reads + 1;
    return Later::START + i;
}

class Vault
{
    private static int secret = 0;
    protected static int shared = 0;

    public static function open(int i): int
    {
        Vault::secret = Vault::secret + i;
        Vault::shared = Vault::shared + 1;
        return Vault::secret % 7 + Vault::shared % 5;
    }
}

class Keeper extends Vault
{
    // An inherited field, by the class that inherits it and by its own.
    public static function share(int i): int
    {
        Keeper::shared = Keeper::shared + i % 3;
        return Vault::shared;
    }
}

class SubKeeper extends Keeper
{
    public static function share(int i): int
    {
        SubKeeper::shared = SubKeeper::shared + 1;
        return SubKeeper::shared;
    }
}

// The initializers run in the order of the classes: First reads a field of
// Second before that has its value, and later code sees the value.
class Order
{
    public static string log = "";
    public static function add(string name, int value): int
    {
        Order::log = Order::log + " " + name + "=" + value;
        return value;
    }
}

class First
{
    public static int a = Order::add("First.a", 1);
    public static int b = Order::add("First.b", First::a + Second::a);
    public static function peek(): int { return Second::a; }
}

class Second
{
    public static int a = Order::add("Second.a", First::b + 10);
    public static final int B = Order::add("Second.B", First::peek() + First::a);
}

class Later
{
    public static int reads = 0;
    public static final int START = 1000;
}

print("order:" + Order::log);
int sum = 0;
for (int round = 0; round < 3; round++)
{
    for (int i = 0; i < 400; i++)
    {
        sum = (sum + readLater(i) + Vault::open(i) + Keeper::share(i) + SubKeeper::share(i)) % 1000003;
    }
    print(sum + " " + Later::reads);
}
