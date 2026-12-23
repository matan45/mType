// MYT-662: the same for a value class, which is copied out of the instance
// it is built in.
import * from "../../lib/json/Json.mt";

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}

Point p = Json::deserializeAs("{\"x\": 5}", "Point");
print(p.x + p.y);
print(p.y);
print(p == new Point(5, 0));
