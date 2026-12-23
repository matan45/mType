// MYT-662: arithmetic on an omitted int field, in the interpreter and in the
// JIT, which reads the slot as an int (it used to hold null).
import * from "../../lib/json/Json.mt";

class Point {
    public int x;
    public int y;
    public constructor() { this.x = 1; this.y = 2; }
    public function bump(): int { this.y = this.y + 1; return this.y; }
}

function sum(Point p, int n): int {
    int total = 0;
    for (int k = 0; k < n; k++) {
        total = total + p.x + p.y;
    }
    return total;
}

Point p = Json::deserializeAs("{\"x\": 2}", "Point");
print(sum(p, 20000));
print(p.bump());
