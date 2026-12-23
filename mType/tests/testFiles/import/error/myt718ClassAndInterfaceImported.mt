// A class and an interface with one name, each from its own file. This
// printed 4 and 2: `new Shape()` took the class, `implements` the interface.
import * from "myt718SameName/ShapeClass.mt";
import * from "myt718SameName/ShapeInterface.mt";

class Square implements Shape {
    public constructor() { }
    public function area(): int { return 2; }
}

print(new Shape().sides());
print(new Square().area());
