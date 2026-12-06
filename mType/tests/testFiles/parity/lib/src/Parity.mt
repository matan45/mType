// MYT-592: the parity workloads. The same code runs in four forms and must
// print the same lines in each:
//   source - parity/pass/parity*.mt (OUTPUT_EXPECTED)
//   .mtc   - the same scripts compiled to .mtc and run from it (MTC_ROUNDTRIP)
//   .mtcLib - this file built as ParityLib.mtcLib, called from a consumer exe
//             and from a consumer program run in-process (parity/consumer,
//             CollectionsTestSuite callbacks)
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
import * from "../../../lib/functional/Function.mt";
import * from "../../../lib/exceptions/IllegalStateException.mt";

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
        // MYT-636: this boxed `+` ended a .mtcLib consumer silently.
        map.merge("x", 5, (a, b) -> a + b);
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

    // MYT-636: lambdas that cross the library boundary in the .mtcLib form.
    // A lambda written here and called here that calls a method and goes on,
    // the caller's lambda called here, and the same lambda run by a stream of
    // this library; each in a loop long enough to be compiled.
    public static function libraryLambdas(Function<Int, Int> fromCaller): void {
        Function<Int, Int> viaMethod = x -> {
            int doubled = Parity::twice(x.getValue());
            return new Int(doubled + 1);
        };
        int sum = 0;
        for (int i = 0; i < 2000; i = i + 1) {
            sum = sum + viaMethod.apply(new Int(i % 10)).getValue();
        }
        print("library lambda " + viaMethod.apply(new Int(3)) + " sum " + sum);
        int callerSum = 0;
        for (int i = 0; i < 2000; i = i + 1) {
            callerSum = callerSum + fromCaller.apply(new Int(i % 10)).getValue();
        }
        print("caller lambda " + fromCaller.apply(new Int(5)) + " sum " + callerSum);
        Int[] data = [1, 2, 3];
        List<Int> mapped = Streams::of<Int>(data).map(viaMethod).collect(Collectors::toList<Int>());
        print("stream of library lambda " + mapped.toString());
    }

    // MYT-636: lambdas made here and called by the caller.
    public static function adder(int k): Function<Int, Int> {
        return x -> new Int(Parity::twice(x.getValue()) + k);
    }

    public static function failing(): Function<Int, Int> {
        return x -> {
            Parity::requireNonNegative(x.getValue());
            return x;
        };
    }

    public static function twice(int v): int { return v * 2; }

    public static function requireNonNegative(int v): void {
        if (v < 0) {
            throw new IllegalStateException("negative " + v);
        }
    }

    // Whether the map runs on the native store: its script fields stay empty
    // (count 0) while size() reports the entries.
    private static function storeBacked(Object map, int size): bool {
        Field count = Class::forName("HashMap").getDeclaredField("count");
        count.setAccessible(true);
        return size > 0 && ((Int) count.get(map)).getValue() == 0;
    }
}
