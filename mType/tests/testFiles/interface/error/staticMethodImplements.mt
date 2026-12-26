// MYT-750: a call through the interface runs a method of the object.
interface Named { function name(int n): string; }
class Apple implements Named {
    public constructor() { }
    public static function name(int n): string { return "apple"; }
}
Named apple = new Apple();
print(apple.name(1));
