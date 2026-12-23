// MYT-662: a plain JSON value fits a field of the matching box class, so
// Int? is an optional number and String? an optional text: present, null or
// left out. JSON null is an error for an int or string field.
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Settings {
    public Int? limit;
    public Float? ratio;
    public Bool? on;
    public String? name;
    public Int[] steps;
    public constructor() { this.steps = new Int[0]; }
}

Settings s = Json::deserializeAs(
    "{\"limit\": 5, \"ratio\": 2, \"on\": true, \"name\": \"n\", \"steps\": [1, null, {\"__type\": \"Int\", \"value\": 3}]}",
    "Settings");
Int? limit = s.limit;
if (limit != null) { print(limit.getValue() + 1); }
Float? ratio = s.ratio;
if (ratio != null) { print(ratio.getValue()); }
Bool? on = s.on;
if (on != null) { print(on.getValue()); }
String? name = s.name;
if (name != null) { print(name.getValue()); }
print(s.steps[0].getValue() + s.steps[2].getValue());
print(s.steps[1] == null);

Settings none = Json::deserializeAs("{\"limit\": null, \"name\": null}", "Settings");
print(none.limit == null);
print(none.name == null);
print(none.ratio == null);
