// MYT-559: fields declared at three levels of the class chain are all
// restored.

import * from "../../lib/json/Json.mt";

class Base {
    public int a;
    public constructor() { this.a = 0; }
}

class Middle extends Base {
    public int b;
    public constructor() : super() { this.b = 0; }
}

class Leaf extends Middle {
    public int c;
    public constructor() : super() { this.c = 0; }
}

Leaf leaf = Json::deserializeAs("{\"a\": 1, \"b\": 2, \"c\": 3}", "Leaf");
print(leaf.a);
print(leaf.b);
print(leaf.c);
