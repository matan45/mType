// MYT-752 (5): an argument is read as the class or interface that the parameter
// names, so a HashMap says what T is of a `Map<String, T>`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";

class Named<T> { public T item; public constructor(T item) { this.item = item; } }
class NamedInt extends Named<Int> { public constructor(Int item) : super(item) { } }

function <T> size(Map<String, T> map): int { return map.size(); }
function <T> firstOf(List<T> list): T { return list.get(0); }
function <T> itemOf(Named<T> named): T { return named.item; }
function <K, V> lookup(Map<K, V> map, K key): V? { return map.get(key); }

print(size(new HashMap<String, Int>()));

HashMap<String, Int> ages = new HashMap<String, Int>();
ages.put("ann", 41);
print(size(ages));
print(lookup(ages, "ann"));
print(lookup(ages, new String("bob")) == null);

ArrayList<Int> numbers = new ArrayList<Int>();
numbers.add(7);
Int first = firstOf(numbers);
print(first + 1);

// The type argument comes from the superclass, not from the class itself.
Int item = itemOf(new NamedInt(new Int(9)));
print(item);

int total = 0;
for (int i = 0; i < 3000; i++) { total = total + firstOf(numbers).getValue(); }
print(total);
