// MYT-718: bare getClass() in an instance method is this.getClass(), without
// an import of lib/reflect, and also where a free getClass() exists.
interface Supplier { function get(): string; }

function getClass(): string { return "free getClass"; }

class Shape {
    public constructor() {}
    public function kind(): string { return getClass().getName(); }
    public function lazyKind(): string {
        Supplier s = () -> getClass().getName();
        return s.get();
    }
    public static function free(): string { return getClass(); }
}

class Circle extends Shape {
    public constructor() : super() {}
}

print(new Shape().kind());
print(new Circle().kind());
print(new Circle().lazyKind());
print(Shape::free());
print(getClass());
