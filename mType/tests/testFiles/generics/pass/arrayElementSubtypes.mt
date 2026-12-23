// An array of a parameterized type takes a subclass or an implementing class
// with those type arguments; only the exact class was accepted. Others are
// still refused.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Bag<T> { public constructor() { } }
class AppleBag extends Bag<Apple> { public constructor() { } }
class Sack<U> extends Bag<U> { public constructor() { } }
interface Source<T> { function name(): string; }
class Tree implements Source<Apple> {
    public constructor() { }
    public function name(): string { return "tree"; }
}

function store(Bag<Apple>[] bags, Object bag): string {
    try {
        bags[0] = (Bag<Apple>) bag;
        return "stored";
    } catch (Exception e) {
        return "refused";
    }
}

Bag<Apple>[] bags = new Bag<Apple>[1];
Source<Apple>[] sources = new Source<Apple>[1];
for (int i = 0; i < 1500; i++) {
    bags[0] = new AppleBag();
    bags[0] = new Sack<Apple>();
    sources[0] = new Tree();
}
print(sources[0].name() + " " + store(bags, new AppleBag()) + " " + store(bags, new Bag<Pear>()));

// The arrays inside collections know their element type.
ArrayList<Source<Apple>> list = new ArrayList<Source<Apple>>();
ArrayList<Bag<Apple>> kinds = new ArrayList<Bag<Apple>>();
HashMap<String, Bag<Apple>> map = new HashMap<String, Bag<Apple>>();
for (int i = 0; i < 1500; i++) {
    list.add(new Tree());
    kinds.add(new AppleBag());
    kinds.add(new Sack<Apple>());
    map.put(new String("k" + (i % 7)), new Sack<Apple>());
}
print(list.get(1499).name() + " " + kinds.size() + " " + map.size());
