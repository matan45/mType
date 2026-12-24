// The overload that runs can answer null; the one declared last cannot, and its
// type was taken.
class Apple { public constructor() { } }
class Pick {
    public static function find(int n): Apple? { return null; }
    public static function find(string name): Apple { return new Apple(); }
}

Apple named = Pick::find("red");
Apple apple = Pick::find(1);
