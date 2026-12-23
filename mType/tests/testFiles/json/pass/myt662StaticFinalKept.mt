// MYT-662: "__static" does not overwrite a static final field (Field.set
// never does either). It is skipped, not refused, because serializing with
// static fields writes it.
import * from "../../lib/json/Json.mt";

class Limits {
    public static final int MAX = 5;
    public static int used = 1;
    public int a;
    public constructor() { this.a = 1; }
}

Limits l = Json::deserializeAs("{\"a\": 2, \"__static\": {\"MAX\": 9, \"used\": 4}}", "Limits");
print(Limits::MAX);
print(Limits::used);
print(l.a);
