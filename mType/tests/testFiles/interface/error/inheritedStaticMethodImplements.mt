// MYT-750: also when the static method is a parent's.
interface Named { function name(): string; }
class Fruit {
    public constructor() { }
    public static function name(): string { return "fruit"; }
}
class Apple extends Fruit implements Named { public constructor() : super() { } }
Named apple = new Apple();
print(apple.name());
