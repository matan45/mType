// MYT-662: a field the JSON leaves out holds its type's default, as in a new
// object before its constructor runs: 0, 0.0, false, "" and null. No field
// initializer runs (init is 0, not 3), as no constructor does.
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Other {
    public int a;
}

class Record {
    public int i;
    public float f;
    public bool b;
    public string s;
    public Int? boxed;
    public Other? maybe;
    public Other other;
    public int[] numbers;
    public int init = 3;
    public final int fixed;
    public constructor() { this.fixed = 9; }
}

Record r = Json::deserializeAs("{}", "Record");
print(r.i);
print(r.f);
print(r.b);
print("[" + r.s + "]");
print(r.s.length());
print(r.boxed == null);
print(r.maybe == null);
print(r.other == null);
print(r.numbers == null);
print(r.init);
print(r.fixed);
