// MYT-662 / MYT-720 error: string is as non-nullable as int; an optional text
// is a String? field (json/pass/myt662BoxedFromScalar.mt).
import * from "../../lib/json/Json.mt";

class Record {
    public string name;
    public constructor() { this.name = "x"; }
}

Record r = Json::deserializeAs("{\"name\": null}", "Record");
print("not reached");
