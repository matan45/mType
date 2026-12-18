// MYT-554: without @Inherited a class annotation stays on its class; an
// interface's annotations and an overridden method's annotations are never
// inherited (as in Java).
import * from "../../lib/reflect/Class.mt";

annotation Marker { }

@Inherited
annotation Shared { }

@Marker
@Shared
interface Shape {
    function area(): int;
}

@Marker
class Base {
    public constructor() { }

    @Marker
    @Shared
    public function run(): int {
        return 1;
    }
}

class Sub extends Base implements Shape {
    public constructor() : super() { }

    public function run(): int {
        return 2;
    }

    public function area(): int {
        return 3;
    }
}

Class sub = Class::forName("Sub");
print("class has Marker: " + sub.hasAnnotation("Marker"));
print("class has Shared (interface): " + sub.hasAnnotation("Shared"));
print("class annotations: " + sub.getAnnotations().length);
print("getAnnotation is null: " + (sub.getAnnotation("Marker") == null));
print("override annotations: " + sub.getDeclaredMethod("run", 0).getAnnotations().length);
print("base method annotations: " + Class::forName("Base").getDeclaredMethod("run", 0).getAnnotations().length);
print("interface keeps its own: " + Class::forName("Shape").getAnnotations().length);

// Expected output:
// class has Marker: false
// class has Shared (interface): false
// class annotations: 0
// getAnnotation is null: true
// override annotations: 0
// base method annotations: 2
// interface keeps its own: 2
