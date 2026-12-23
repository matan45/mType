// MYT-661: one key, three declarations of different types. The nearest one
// takes the value, converted with its own type; the others get their defaults.
import * from "../../lib/json/Json.mt";

class Top {
    public int x;
    public constructor() { this.x = 1; }
    public function topX(): int { return this.x; }
}

class Middle extends Top {
    public string x;
    public constructor() : super() { this.x = "m"; }
    public function middleX(): string { return this.x; }
}

class Leaf extends Middle {
    public float x;
    public constructor() : super() { this.x = 1.0; }
}

Leaf leaf = Json::deserializeAs("{\"x\": 2.5}", "Leaf");
print(leaf.x);
print("[" + leaf.middleX() + "]");
print(leaf.topX() + 1);
