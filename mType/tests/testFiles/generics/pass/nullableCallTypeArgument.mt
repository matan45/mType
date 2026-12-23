// A nullable type argument at a call: `id<Apple?>(null)`. It used to be a parse
// error; only declared types and `new` took one.
class Apple {
    public int grams = 5;
    public constructor() { }
}

class Pair<A, B> {
    public A? first;
    public B? second;
    public constructor() { }
}

interface Echo {
    function <T> back(T value): T;
}

class Tools implements Echo {
    public constructor() { }
    public static function <T> pick(T a, T b): T { return a; }
    public function <T> same(T value): T { return value; }
    public function <T> back(T value): T { return value; }
}

function <T> id(T value): T { return value; }
function <A, B> makePair(A a, B b): Pair<A, B> {
    Pair<A, B> pair = new Pair<A, B>();
    pair.first = a;
    pair.second = b;
    return pair;
}
function <T> holds(Object value): bool { return value isClassOf T; }
function <T> forwards(T? value): T? { return id<T?>(value); }

print(id<Apple?>(null) == null);
print(Tools::pick<Apple?>(null, new Apple()) == null);
Tools tools = new Tools();
print(tools.same<Apple?>(null) == null);
Echo echo = tools;
print(echo.back<Apple?>(null) == null);
print(forwards<Apple>(null) == null);

Apple? kept = id<Apple?>(new Apple());
if (kept != null) {
    print(kept.grams);
}

// Among several, nested, and before a closing `>>`.
Pair<Apple?, Apple> pair = makePair<Apple?, Apple>(null, new Apple());
print(pair.first == null);
print(id<Pair<Apple?, Pair<Apple, Apple?>>>(new Pair<Apple?, Pair<Apple, Apple?>>()) != null);

// At run time `Apple?` is `Apple`.
print(holds<Apple?>(new Apple()));
print(holds<Apple?>(new Tools()));

// A conditional that looks like one stays a conditional.
int a = 1;
int b = 2;
int c = 9;
int d = 3;
bool chosen = a < b ? c > (d) : false;
print(chosen);
print(a < b ? c : d);
