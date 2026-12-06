// MYT-585 AC6: Collectors::groupingBy and toMap return a LinkedHashMap, so the
// groups (and toMap entries) come in the order of the first element with each
// key, for native (Int, String) and user-class keys, through a Map<K, V>
// receiver and for-each.
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Dept {
    public string name;
    constructor(string name) { this.name = name; }
    public function hashCode(): int { return 1; }
    public function equals(Dept other): bool { return this.name == other.name; }
    public function toString(): string { return this.name; }
}

Int[] nums = [9, 4, 7, 2, 8, 5, 3];
Map<Int, List<Int>> byMod = Streams::of<Int>(nums).collect(Collectors::groupingBy<Int, Int>(x -> new Int(x.getValue() % 3)));
string keys = "";
for (Int k : byMod) { keys = keys + k + " "; }
print("mod groups in first-occurrence order: " + keys + "-> " + byMod.toString());

String[] words = [new String("kiwi"), new String("apple"), new String("kale"), new String("fig"), new String("avocado")];
Map<String, List<String>> byFirst = Streams::of<String>(words).collect(Collectors::groupingBy<String, String>(w -> w.substring(0, 1)));
print("by first letter: " + byFirst.toString());

Map<String, Int> lengths = Streams::of<String>(words).collect(Collectors::toMap<String, String, Int>(w -> w, w -> new Int(w.length())));
print("toMap in encounter order: " + lengths.toString());

Dept[] depts = [new Dept("ops"), new Dept("eng"), new Dept("ops"), new Dept("hr"), new Dept("eng")];
Map<Dept, List<Dept>> byDept = Streams::of<Dept>(depts).collect(Collectors::groupingBy<Dept, Dept>(d -> d));
print("user keys: " + byDept.keys().toString() + " sizes " + byDept.get(new Dept("ops")).size() + byDept.get(new Dept("eng")).size() + byDept.get(new Dept("hr")).size());

// Expected output:
// mod groups in first-occurrence order: 0 1 2 -> {0=[9, 3], 1=[4, 7], 2=[2, 8, 5]}
// by first letter: {k=[kiwi, kale], a=[apple, avocado], f=[fig]}
// toMap in encounter order: {kiwi=4, apple=5, kale=4, fig=3, avocado=7}
// user keys: [ops, eng, hr] sizes 221
