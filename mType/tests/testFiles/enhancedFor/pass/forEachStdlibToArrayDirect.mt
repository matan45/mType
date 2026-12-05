// MYT-619: the stdlib toArray() shapes, iterated directly in the loop header,
// stay array loops: on a class-typed receiver, on an interface-typed receiver
// (toArray is declared on Iterable), on a map (keys), and at the end of a
// stream pipeline.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    ArrayList<Int> list = new ArrayList<Int>();
    for (int i = 1; i <= 6; i = i + 1) {
        list.add(new Int(i));
    }

    int classSum = 0;
    for (Int v : list.toArray()) {
        classSum = classSum + v.getValue();
    }
    print("class receiver: " + classSum);

    List<Int> asList = list;
    int ifaceSum = 0;
    for (Int v : asList.toArray()) {
        ifaceSum = ifaceSum + v.getValue();
    }
    print("interface receiver: " + ifaceSum);

    HashMap<Int, Int> map = new HashMap<Int, Int>();
    map.put(new Int(1), new Int(10));
    map.put(new Int(2), new Int(20));
    int keySum = 0;
    for (Int k : map.toArray()) {
        keySum = keySum + k.getValue();
    }
    print("map keys: " + keySum);

    int evenSum = 0;
    for (Int v : list.stream().filter(v -> v.getValue() % 2 == 0).toArray()) {
        evenSum = evenSum + v.getValue();
    }
    print("stream pipeline: " + evenSum);
}
main();

// Expected output:
// class receiver: 21
// interface receiver: 21
// map keys: 3
// stream pipeline: 12
