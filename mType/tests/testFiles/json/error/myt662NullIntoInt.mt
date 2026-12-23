// MYT-662 error: null is no int (it used to be stored).
import * from "../../lib/json/Json.mt";

class Record {
    public int count;
    public constructor() { this.count = 1; }
}

Record r = Json::deserializeAs("{\"count\": null}", "Record");
print("not reached");
