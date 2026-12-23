// MYT-662 error: null inside an int[]; the message names the field.
import * from "../../lib/json/Json.mt";

class Record {
    public int[] counts;
    public constructor() { this.counts = new int[0]; }
}

Record r = Json::deserializeAs("{\"counts\": [1, null, 3]}", "Record");
print("not reached");
