// MYT-558: a member inherited from a generic parent is viewed through the
// parent as the subclass extends it: through Sub extends Base<String>, Base's
// field and method report String and are declared by Base<String>; through
// Mid<String> (Mid<U> extends Base<U[]>) by Base<String[]>; through
// Wrap<Int> (Wrap<T> extends Base<List<T>>) by Base<List<Int>>. Through the
// open Mid there is nothing to substitute: Base's own B. A static member is
// one member of the class: declared by the open Base everywhere.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/List.mt";

class Base<B> {
    public B base;
    public static int created = 0;

    public constructor(B base) {
        this.base = base;
    }

    public function echo(B value): B {
        return value;
    }
}

class Sub extends Base<String> {
    public constructor() : super(new String("sub")) { }
}

class Mid<U> extends Base<U[]> {
    public constructor(U[] items) : super(items) { }
}

class Wrap<T> extends Base<List<T>?> {
    public constructor() : super(null) { }
}

function describe(string label, Class owner): void {
    Field base = owner.getField("base");
    Method echo = owner.getMethod("echo", 1);
    print(label + ": base " + base.getType().getName() + " by " + base.getDeclaringClass().getName() +
          ", echo " + echo.getParameterTypes()[0].getName() + " -> " + echo.getReturnType().getName() +
          " by " + echo.getDeclaringClass().getName());
}

describe("Sub", Class::forName("Sub"));
describe("Mid<String>", Class::forName("Mid<String>"));
describe("Wrap<Int>", Class::forName("Wrap<Int>"));
describe("Mid", Class::forName("Mid"));
Field created = Class::forName("Sub").getField("created");
print("static: by " + created.getDeclaringClass().getName() + " same=" +
      (created == Class::forName("Base").getField("created")));
Sub sub = new Sub();
print("instance: " + sub.getClass().getField("base").getType().getName());

// Expected output:
// Sub: base String by Base<String>, echo String -> String by Base<String>
// Mid<String>: base String[] by Base<String[]>, echo String[] -> String[] by Base<String[]>
// Wrap<Int>: base List<Int> by Base<List<Int>>, echo List<Int> -> List<Int> by Base<List<Int>>
// Mid: base B by Base, echo B -> B by Base
// static: by Base same=true
// instance: String
