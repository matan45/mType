// MYT-662 (host test, JsonTestSuite.cpp): deserialized objects that end up in
// reference cycles. Loaded with parseAndRegisterClasses.
import * from "../lib/json/Json.mt";
import * from "../lib/collections/LinkedList.mt";
import * from "../lib/primitives/Int.mt";

class Node1 {
    public int v;
    public Node1? next;
    public constructor(int v) { this.v = v; this.next = null; }
}

function selfCycles(int n): void {
    for (int i = 0; i < n; i++) {
        Node1 a = Json::deserializeAs("{\"v\": 1}", "Node1");
        a.next = a;
    }
}

function linkedLists(int n): void {
    string json = "{\"__type\":\"LinkedList\",\"__collection\":\"list\",\"__generics\":{\"T\":\"Int\"},\"elements\":[1,2,3]}";
    for (int i = 0; i < n; i++) {
        LinkedList<Int> list = Json::deserializeAs(json, "LinkedList");
    }
}
