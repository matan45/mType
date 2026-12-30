import * from "../../lib/json/Json.mt";

class Counts {
    public int[] list;
    public constructor() { this.list = new int[0]; }
}

Counts c = Json::deserializeAs("{\"list\": [1, 2.5]}", "Counts");
