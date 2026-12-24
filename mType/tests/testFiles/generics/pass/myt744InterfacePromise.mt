// MYT-744: promises as type arguments of an interface, and as its parameters.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Keeper { function put(Promise<Int> value): void; }
interface Taker<T> { function take(T value): T; }

class Last implements Keeper {
    public Promise<Int>? last;
    public constructor() { this.last = null; }
    public function put(Promise<Int> value): void { this.last = value; }
}

function async later(int n): Promise<Int> { return new Int(n); }

function async run(): Promise<Int> {
    List<Promise<Int>> list = new ArrayList<Promise<Int>>();
    list.add(later(1));
    list.add(later(2));
    Promise<Int> first = list.get(0);
    Int one = await first;
    Int two = await list.get(1);

    Map<String, Promise<Int>> map = new HashMap<String, Promise<Int>>();
    map.put("three", later(3));

    Last last = new Last();
    Keeper keeper = last;
    keeper.put(later(4));
    Promise<Int>? kept = last.last;
    if (kept != null) { print(await kept); }

    Taker<Promise<Int>> same = value -> value;
    print(await same.take(later(5)));
    return new Int(one + two);
}

print(await run());
