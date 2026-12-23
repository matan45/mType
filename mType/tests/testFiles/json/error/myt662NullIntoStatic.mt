// MYT-662 error: null into a static int field.
import * from "../../lib/json/Json.mt";

class Record {
    public static int total = 5;
    public int a;
    public constructor() { this.a = 1; }
}

Record r = Json::deserializeAs("{\"a\": 1, \"__static\": {\"total\": null}}", "Record");
print("not reached");
