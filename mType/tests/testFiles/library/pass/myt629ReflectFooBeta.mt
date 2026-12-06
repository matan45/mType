// MYT-629: the second interpreter's Foo for "MYT-629 reflection sees each
// interpreter's own class" (see myt629ReflectFooAlpha.mt).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";

class Foo {
    public int beta;
    public constructor() { this.beta = 2; }
}

function fooFieldName(): string {
    Field[] fields = Class::forName("Foo").getDeclaredFields();
    return fields[0].getName();
}
