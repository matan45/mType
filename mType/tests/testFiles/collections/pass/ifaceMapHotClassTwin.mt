// MYT-566 class twin of ifaceMapHot.mt: the same hot loops through a
// HashMap<Int, Int>-typed parameter and local. Only the declared types differ;
// the two .expected files must stay identical.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

function churnMap(HashMap<Int, Int> m, int round): int {
    m.clear();
    for (int i = 0; i < 600; i = i + 1) {
        m.put(i, i + round);
    }
    int s = 0;
    for (int i = 0; i < 600; i = i + 1) {
        s = s + m.get(i).getValue();
    }
    if (m.containsKey(599)) {
        s = s + 1;
    }
    if (m.containsKey(600)) {
        s = s + 1000;
    }
    if (m.containsValue(round)) {
        s = s + 1;
    }
    m.remove(0);
    s = s + m.size();
    Int[] keys = m.getKeys();
    for (int i = 0; i < keys.length; i = i + 1) {
        s = s + keys[i].getValue();
    }
    Iterator<Int> it = m.iterator();
    int n = 0;
    while (it.hasNext()) {
        it.next();
        n = n + 1;
    }
    it.close();
    return s + n;
}

function main(): void {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    int total = 0;
    for (int r = 0; r < 120; r = r + 1) {
        total = total + churnMap(m, r);
    }
    print("total=" + total);
    print("size=" + m.size());
    print("get 599=" + m.get(599).getValue());
}
main();

// Expected output:
// total=47556000
// size=599
// get 599=718
