// MYT-750: a type parameter named like a class: Tray<Apple> has no say in
// what the parameter Apple of its parent's methods means.
class Apple { public constructor() { } }
class Pear { public constructor() { } }

class Plate {
    public constructor() { }
    public static function name(Apple x): string { return "Apple"; }
    public static function name(Object x): string { return "Object"; }
    public function put(Apple x): string { return "Apple"; }
    public function put(Object x): string { return "Object"; }
}
class Tray<Apple> extends Plate {
    public constructor() : super() { }
    public static function pass(Pear pear): string { return name(pear); }
}

print(Tray::name(new Apple()) + " " + Tray::name(new Pear()) + " " + Tray::pass(new Pear()));
Tray<Pear> tray = new Tray<Pear>();
print(tray.put(new Apple()) + " " + tray.put(new Pear()));
