// MYT-662 error: an element of the wrong type; it used to be stored.
import * from "../../lib/json/Json.mt";

class Record {
    public int[] counts;
    public constructor() { this.counts = new int[0]; }
}

Record r = Json::deserializeAs("{\"counts\": [1, \"two\"]}", "Record");
print("not reached");
