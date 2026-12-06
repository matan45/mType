// MYT-592: the parity workloads. The same code runs in four forms and must
// print the same lines in each:
//   source - parity/pass/parity*.mt (OUTPUT_EXPECTED)
//   .mtc   - the same scripts compiled to .mtc and run from it (MTC_ROUNDTRIP)
//   .mtcLib - this file built as ParityLib.mtcLib, called from a consumer exe
//             (parity/consumer, CollectionsTestSuite callback). Red until
//             MYT-636: the consumer stops silently in streamPipelineCollect.
//   exe    - this file compiled from source into parity/exe (addExeTest)
import * from "../../../lib/collections/ArrayList.mt";
import * from "../../../lib/collections/LinkedList.mt";
import * from "../../../lib/collections/HashSet.mt";
import * from "../../../lib/collections/HashMap.mt";
import * from "../../../lib/interfaces/List.mt";
import * from "../../../lib/interfaces/Set.mt";
import * from "../../../lib/interfaces/Map.mt";
import * from "../../../lib/stream/Stream.mt";
import * from "../../../lib/stream/Streams.mt";
import * from "../../../lib/stream/Collectors.mt";
import * from "../../../lib/primitives/Int.mt";
import * from "../../../lib/primitives/String.mt";
import * from "../../../lib/reflect/Class.mt";
import * from "../../../lib/reflect/Field.mt";

class ParityKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(ParityKey other): bool { return this.row == other.row && this.col == other.col; }
    public function toString(): string { return "(" + this.row + "," + this.col + ")"; }
}

class Parity {
    // List, set and map basics through interface-typed variables.
    public static function collectionsCore(): void {
        List<Int> list = new ArrayList<Int>();
        list.add(3);
        list.add(0, 1);
        list.add(2);
        List<Int> linked = new LinkedList<Int>();
        linked.addAll(list.toArray());
        print("lists " + list.toString() + " " + linked.toString() + " equal " + list.equals(linked));
        Set<String> set = new HashSet<String>();
        set.add("b");
        set.add("a");
        set.add("b");
        print("set size " + set.size() + " contains a " + set.contains("a"));
        Map<String, Int> map = new HashMap<String, Int>();
        map.put("x", 1);
        // new Int(a + b) spelled out: `(a, b) -> a + b` here ends a .mtcLib
        // consumer silently (MYT-636), and the forms after it would go
        // unchecked there.
        map.merge("x", 5, (a, b) -> new Int(a.getValue() + b.getValue()));
        map.put("y", 2);
        print("map x " + map.get("x") + " size " + map.size() + " getOrDefault " + map.getOrDefault("z", 9));
    }

    // HashMap with an Int key (native store expected) and a user-class key
    // (script HashMap.mt path): same results, and which backing each uses.
    public static function hashMapNativeAndUserKey(): void {
        HashMap<Int, Int> native = new HashMap<Int, Int>();
        HashMap<ParityKey, Int> user = new HashMap<ParityKey, Int>();
        for (int i = 0; i < 40; i = i + 1) {
            native.put(i % 25, i);
            user.put(new ParityKey(i % 5, i % 5), i);
        }
        native.remove(3);
        user.remove(new ParityKey(3, 3));
        print("native size " + native.size() + " get 24 " + native.get(24) + " containsKey 3 " + native.containsKey(3));
        print("user size " + user.size() + " get (4,4) " + user.get(new ParityKey(4, 4)) + " containsKey (3,3) " + user.containsKey(new ParityKey(3, 3)));
        print("native store: Int key " + Parity::storeBacked(native, native.size()) + ", user key " + Parity::storeBacked(user, user.size()));
    }

    // filter, map, sorted and collect.
    public static function streamPipelineCollect(): void {
        Int[] data = [5, 3, 8, 1, 9, 2];
        List<Int> evensDoubledDesc = Streams::of<Int>(data)
            .filter(x -> x.getValue() % 2 == 0)
            .map(x -> new Int(x.getValue() * 10))
            .sorted((a, b) -> b.getValue() - a.getValue())
            .collect(Collectors::toList<Int>());
        print("pipeline " + evensDoubledDesc.toString());
        Map<Int, List<Int>> byMod = Streams::of<Int>(data).collect(Collectors::groupingBy<Int, Int>(x -> new Int(x.getValue() % 3)));
        print("grouped " + byMod.toString());
        print("reduce " + Streams::of<Int>(data).reduce(0, (a, b) -> a + b));
    }

    // findFirst and min return T?: null on an empty stream.
    public static function nullableTerminals(): void {
        Int[] data = [7, 4, 9];
        Int[] none = new Int[0];
        Int? first = Streams::of<Int>(data).findFirst();
        Int? least = Streams::of<Int>(data).min((a, b) -> a.getValue() - b.getValue());
        Int? missing = Streams::of<Int>(none).findFirst();
        if (first != null && least != null) {
            print("first " + first + " min " + least);
        }
        print("empty findFirst null " + (missing == null) + ", empty min null " + (Streams::of<Int>(none).min((a, b) -> a.getValue() - b.getValue()) == null));
    }

    // A lambda that captures a local and updates it.
    public static function lambdaCapture(): void {
        int total = 0;
        int calls = 0;
        Int[] data = [1, 2, 3, 4];
        Streams::of<Int>(data).forEach(x -> {
            total = total + x.getValue();
            calls = calls + 1;
        });
        print("captured total " + total + " calls " + calls);
    }

    // Whether the map runs on the native store: its script fields stay empty
    // (count 0) while size() reports the entries.
    private static function storeBacked(Object map, int size): bool {
        Field count = Class::forName("HashMap").getDeclaredField("count");
        count.setAccessible(true);
        return size > 0 && ((Int) count.get(map)).getValue() == 0;
    }
}
