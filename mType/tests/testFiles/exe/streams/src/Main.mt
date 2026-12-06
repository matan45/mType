// Test: Streams in a standalone exe (MYT-592): filter, map, sorted, reduce and
// collect run through StreamImpl in the exe, with the same results as from
// source.
import * from "collections/ArrayList.mt";
import * from "interfaces/List.mt";
import * from "stream/Stream.mt";
import * from "stream/Collectors.mt";
import * from "primitives/Int.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        ArrayList<Int> list = new ArrayList<Int>();
        list.add(new Int(1));
        list.add(new Int(2));
        list.add(new Int(3));
        list.add(new Int(4));
        list.add(new Int(5));

        print("Even numbers:");
        Int[] evens = list.stream().filter(x -> x.getValue() % 2 == 0).toArray();
        for (Int item : evens) {
            print("  " + item);
        }

        print("Doubled:");
        List<Int> doubled = list.stream().map(x -> new Int(x.getValue() * 2)).collect(Collectors::toList<Int>());
        for (Int item : doubled) {
            print("  " + item);
        }

        Int sum = list.stream().reduce(0, (a, b) -> a + b);
        print("Sum: " + sum);

        Int[] desc = list.stream().sorted((a, b) -> b.getValue() - a.getValue()).limit(2).toArray();
        print("Top two: " + desc[0] + ", " + desc[1]);

        print("Size: " + list.size());

        print("Streams test passed");
    }
}
