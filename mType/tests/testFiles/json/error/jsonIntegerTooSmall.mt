import * from "../../lib/json/Json.mt";

class Counts {
    public int n;
    public constructor() { this.n = 0; }
}

Counts c = Json::deserializeAs("{\"n\": -1e30}", "Counts");
