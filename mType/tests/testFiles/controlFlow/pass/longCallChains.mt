// MYT-742: long chains of calls. The type of a call depends on its receiver and,
// for every overload it could mean, on its arguments. Each was worked out again
// at every level, so a chain of 18 calls took 9 seconds to compile.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/stream/Streams.mt";

interface Counter {
    function add(int x): Counter;
    function total(): int;
}

class Tally implements Counter {
    private int sum = 0;
    public function add(int x): Counter { this.sum = this.sum + x; return this; }
    public function total(): int { return this.sum; }
    public function next(): Tally { this.sum = this.sum + 1; return this; }
    public function sixty(): Tally {
        return this.next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next().next();
    }
}

class Bag<T> {
    private T last;
    private int size = 0;
    public constructor(T first) { this.last = first; }
    public function put(T x): Bag<T> { this.last = x; this.size = this.size + 1; return this; }
    public function getLast(): T { return this.last; }
    public function count(): int { return this.size; }
}

class Overloaded {
    public function f(int x): int { return x + 1; }
    public function f(string x): string { return x + "!"; }
    public function f(int x, int y): int { return x + y; }
}

Counter counter = new Tally();
print(counter.add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).add(1).total());
print((new Tally()).sixty().total());

Bag<Int> bag = new Bag<Int>(new Int(0));
print(bag.put(new Int(0)).put(new Int(1)).put(new Int(2)).put(new Int(3)).put(new Int(4)).put(new Int(5)).put(new Int(6)).put(new Int(7)).put(new Int(8)).put(new Int(9)).put(new Int(10)).put(new Int(11)).put(new Int(12)).put(new Int(13)).put(new Int(14)).put(new Int(15)).put(new Int(16)).put(new Int(17)).put(new Int(18)).put(new Int(19)).put(new Int(20)).put(new Int(21)).put(new Int(22)).put(new Int(23)).put(new Int(24)).put(new Int(25)).put(new Int(26)).put(new Int(27)).put(new Int(28)).put(new Int(29)).put(new Int(30)).put(new Int(31)).put(new Int(32)).put(new Int(33)).put(new Int(34)).put(new Int(35)).put(new Int(36)).put(new Int(37)).put(new Int(38)).put(new Int(39)).put(new Int(40)).put(new Int(41)).put(new Int(42)).put(new Int(43)).put(new Int(44)).put(new Int(45)).put(new Int(46)).put(new Int(47)).put(new Int(48)).put(new Int(49)).put(new Int(50)).put(new Int(51)).put(new Int(52)).put(new Int(53)).put(new Int(54)).put(new Int(55)).put(new Int(56)).put(new Int(57)).put(new Int(58)).put(new Int(59)).getLast().getValue());
print(bag.count());

ArrayList<Int> numbers = new ArrayList<Int>();
for (int i = 0; i < 3; i++) { numbers.add(new Int(i)); }
numbers.stream().map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).map(x -> new Int(x.getValue() + 1)).forEach(x -> print(x.getValue()));

Overloaded o = new Overloaded();
print(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(0)))))))))))))))))))))))))))))));
print(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f(o.f("s")))))))))))))))))))));
print(o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, o.f(1, 0))))))))))))))))))))))))));
