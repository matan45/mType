// MYT-538: host tests of reflection state across a rebuild and between two
// interpreters (ScriptApiNativeTestSuite, "MYT-538 ..."). The first
// build of the same script is myt538ReflectFooFirst.mt: only the field's name differs.
import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Field.mt";

class Foo {
    public int secondBuild;

    public constructor() {
        this.secondBuild = 1;
    }
}

function fooFieldName(): string {
    Field[] fields = Class::forName("Foo").getDeclaredFields();
    return fields[0].getName();
}

// The raw handle of Foo's mirror, for the host to keep across a rebuild or to
// pass to another interpreter.
function fooHandle(): int {
    return Class::forName("Foo").getNativeHandle();
}

// The mirror itself, for a host to keep as an api::Class (MYT-540).
function fooClass(): Class {
    return Class::forName("Foo");
}

function newFoo(): Foo {
    return new Foo();
}

// Reflects on whatever class `handle` names in this interpreter.
function firstFieldOfHandle(int handle): string {
    int[] fields = __reflect_getFields(handle, true);
    return __reflect_getFieldName(fields[0]);
}
