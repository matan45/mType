// MYT-662 / MYT-720 error: null inside a string[]; the message names the field.
import * from "../../lib/json/Json.mt";

class Record {
    public string[] tags;
    public constructor() { this.tags = new string[0]; }
}

Record r = Json::deserializeAs("{\"tags\": [\"a\", null]}", "Record");
print("not reached");
