// MYT-662 error: an abstract class has no instances, from JSON either.
import * from "../../lib/json/Json.mt";

abstract class Record {
    public int a;
    public constructor() { this.a = 1; }
}

Record r = Json::deserializeAs("{\"a\": 3}", "Record");
print("not reached");
