import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";

class Counts {
    public Int? box;
    public constructor() { }
}

Counts c = Json::deserializeAs("{\"box\": 3.7}", "Counts");
