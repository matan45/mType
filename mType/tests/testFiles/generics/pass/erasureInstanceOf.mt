import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Bool.mt";

// instanceof checks with generic types
class Container<T> {
    T data;

    public function setData(T d): void {
        data = d;
    }

    public function hasData(): Bool {
        return new Bool(data != null);
    }
}

class Base {
    String id;

    public constructor(String i) {
        id = i;
    }
}

class Derived extends Base {
    public constructor(String i) : super(i) {
    }
}

// MYT-600: generic type arguments are invariant, so a Container<Base> parameter no
// longer accepts a Container<Derived>; the bounded type parameter states the intent.
function <T extends Base> checkContainer(Container<T> container): void {
    if (container.hasData()) {
        print("Container has data");
    } else {
        print("Container is empty");
    }
}

function main(): void {
    Container<Derived> derivedContainer = new Container<Derived>();
    derivedContainer.setData(new Derived(new String("D1")));

    // Check runtime type despite erasure
    checkContainer(derivedContainer);
}

main();
