// MYT-559: deserializing does not run a constructor ("constructor ran" is
// never printed) and an unknown key is ignored. A key the JSON leaves out
// leaves the field unset: today an int field then reads back as null (pinned
// here; MYT-662).

import * from "../../lib/json/Json.mt";

class Counter {
    public int count;
    public int step;
    public constructor() {
        this.count = 100;
        this.step = 3;
        print("constructor ran");
    }
}

Counter c = Json::deserializeAs("{\"count\": 5, \"unknown\": 1}", "Counter");
print(c.count);
print(c.step);
