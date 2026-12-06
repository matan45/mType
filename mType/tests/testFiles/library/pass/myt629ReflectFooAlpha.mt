// MYT-629: bootstrap of "MYT-629 reflection sees each interpreter's own class"
// (LibraryTestSuite_ProcessState.cpp), with myt629ReflectFooBeta.mt: two
// interpreters each declare a class Foo with another field.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";

class Foo {
    public int alpha;
    public constructor() { this.alpha = 1; }
}

function fooFieldName(): string {
    Field[] fields = Class::forName("Foo").getDeclaredFields();
    return fields[0].getName();
}
