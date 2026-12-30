// MYT-558 (host test, ReflectionTestSuite_Views.cpp): views of Box through a
// type argument the host removes. Box<Foo>'s members go with Foo; the open
// Box's stay, and a method's own type parameter U, minted through the view,
// keeps its bounds (it is declared by the open method).
import * from "../../lib/reflect/Class.mt";

class Foo {
    public constructor() { }
}

class Box<T> {
    public T? value;

    public constructor() {
        this.value = null;
    }

    public function <U> pick(U other): U {
        return other;
    }
}
