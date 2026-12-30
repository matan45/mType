// MYT-559: a value class is restored both nested in an object and as the
// top-level target.

import * from "../../lib/json/Json.mt";

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) {
        this.x = x;
        this.y = y;
    }
}

class Shape {
    public string name;
    public Point origin;
    public constructor(string name, Point origin) {
        this.name = name;
        this.origin = origin;
    }
}

Shape s = new Shape("square", new Point(3, 4));
string json = Json::serialize(s);
print(json);
Shape back = Json::deserializeAs(json, "Shape");
print(back.name);
print(back.origin.x + back.origin.y);

Point p = Json::deserializeAs("{\"x\": 5, \"y\": 6}", "Point");
print(p.x * p.y);
