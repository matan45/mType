// MYT-566 hot variant: churnList takes a List<Int> parameter and runs
// 600-iteration loops (OSR fires at 500 iterations); main calls it 120 times
// (JIT compile at 100 calls). Every call goes through the interface-typed
// receiver. NOTE: this passes under JIT only because add() through List<Int>
// stores raw ints (MYT-614 item 2); with boxed Int elements MYT-614 item 6
// breaks the hot indexOf (see the class twin). If item 2 is fixed before
// item 6, expect this test to fail under JIT as well.
// Class twin: ifaceListHotClassTwin.mt (identical .expected).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

function churnList(List<Int> xs, int round): int {
    xs.clear();
    for (int i = 0; i < 600; i = i + 1) {
        xs.add(i);
    }
    int s = 0;
    for (int i = 0; i < xs.size(); i = i + 1) {
        s = s + xs.get(i).getValue();
    }
    xs.set(0, round);
    s = s + xs.first().getValue();
    if (xs.contains(599)) {
        s = s + 1;
    }
    s = s + xs.indexOf(300);
    xs.removeAt(xs.size() - 1);
    s = s + xs.size();
    Iterator<Int> it = xs.iterator();
    int n = 0;
    while (it.hasNext()) {
        it.next();
        n = n + 1;
    }
    it.close();
    return s + n;
}

function main(): void {
    List<Int> xs = new ArrayList<Int>();
    int total = 0;
    for (int r = 0; r < 120; r = r + 1) {
        total = total + churnList(xs, r);
    }
    print("total=" + total);
    print("size=" + xs.size());
    print("first=" + xs.first().getValue());
}
main();

// Expected output:
// total=21751020
// size=599
// first=119
