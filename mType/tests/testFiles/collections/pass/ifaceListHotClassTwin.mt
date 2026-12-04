// MYT-566 class twin of ifaceListHot.mt: the same hot loops through an
// ArrayList<Int>-typed parameter and local. Only the declared types differ;
// the two .expected files must stay identical.
// CANARY MYT-614 (item 6), JIT only: in JIT/OSR-compiled code, Int.equals on an
// element of a T[] field returns true for every element, so ArrayList.indexOf(300)
// returns 200, then 1, then 0 once the loop or method is compiled (total is
// 21715618 instead of 21751020). The interpreter and the interface twin (whose
// elements are raw ints, MYT-614 item 2) are correct.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

function churnList(ArrayList<Int> xs, int round): int {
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
    ArrayList<Int> xs = new ArrayList<Int>();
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
