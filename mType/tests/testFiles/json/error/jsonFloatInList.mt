import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

class Counts {
    public ArrayList<Int>? items;
    public constructor() { }
}

Counts c = Json::deserializeAs("{\"items\": {\"__type\": \"ArrayList\", \"__collection\": \"list\", \"__generics\": {\"T\": \"Int\"}, \"elements\": [6, 7.5]}}", "Counts");
