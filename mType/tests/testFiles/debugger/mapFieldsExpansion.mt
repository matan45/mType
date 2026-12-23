// Debugger fixture: the fields of a HashMap and a HashSet whose entries the
// runtime keeps outside them. The suite drives the class via interop and sets a
// breakpoint on line 20.

import * from "../lib/collections/HashMap.mt";
import * from "../lib/collections/HashSet.mt";
import * from "../lib/primitives/Int.mt";

class MapFieldsTarget {
    public constructor() {}

    public function step(int n): int {
        HashMap<Int, Int> map = new HashMap<Int, Int>();
        HashSet<Int> set = new HashSet<Int>();
        for (int i = 0; i < n; i++) {
            map.put(new Int(i), new Int(i * i));
            set.add(new Int(i));
        }
        int before = map.size() + set.size();
        return before + map.get(new Int(2)).getValue() + map.size() + set.size();
    }
}
