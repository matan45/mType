// MYT-565 probe 7 control: on a NON-generic class receiver, a method that
// returns `Int?` IS treated as nullable, and calling a method on the result
// without a null check is rejected at compile time. This shows that probes
// 7c and 7e are a gap specific to generic/interface receivers, not
// "nullable returns are never checked".

import * from "../../lib/primitives/Int.mt";

class IntHolder {
    private Int item;
    public constructor(Int item) { this.item = item; }
    public function find(int key): Int? {
        if (key == 0) {
            return this.item;
        }
        return null;
    }
}

IntHolder ih = new IntHolder(new Int(5));
print(ih.find(0).getValue());

// Expected error: Cannot call method 'getValue' on nullable receiver
