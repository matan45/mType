// MYT-614 (item 1), JIT variant: for-each over a List<Int>-typed source in a
// function hot enough to be compiled and OSR'd. An interface-typed source
// takes the iterator path (GET_ITERATOR / ITERATOR_HAS_NEXT / ITERATOR_NEXT),
// not the ArrayList fast path. It used not to compile at all ("class
// definition not found"). Pairs with forEachArrayListHotLoop.mt.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function sumList(List<Int> list): int {
    int s = 0;
    for (Int v : list) {
        s = s + v.getValue();
    }
    return s;
}

function main(): void {
    List<Int> list = new ArrayList<Int>();
    for (int i = 1; i <= 5; i = i + 1) {
        list.add(i);
    }

    int N = 20000;
    int total = 0;
    for (int i = 0; i < N; i = i + 1) {
        total = total + sumList(list);
    }
    print("total=" + total);
}

main();

// Expected output:
// total=300000
