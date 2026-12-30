// MYT-558: members of Box<Int>, Box<String> and the open Box are distinct
// mirrors of one declaration; each lookup through one view gives the same
// mirror again (listing and lookup included), and an inherited member reached
// through Sub is the mirror of Base<String>'s member.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T value;

    public constructor(T value) {
        this.value = value;
    }

    public function get(): T {
        return this.value;
    }
}

class Base<B> {
    public B base;

    public constructor(B base) {
        this.base = base;
    }
}

class Sub extends Base<String> {
    public constructor() : super(new String("s")) { }
}

Class ints = Class::forName("Box<Int>");
Class strings = Class::forName("Box<String>");
Class open = Class::forName("Box");
Field a = ints.getField("value");
Field b = strings.getField("value");
Field c = open.getField("value");
print("fields distinct: " + (a != b) + " " + (a != c) + " " + (b != c));
print("field again: " + (a == ints.getField("value")) + " " + (a == ints.getFields()[0]));
Method ma = ints.getMethod("get", 0);
print("methods distinct: " + (ma != strings.getMethod("get", 0)) + " " + (ma != open.getMethod("get", 0)));
print("method again: " + (ma == ints.getMethod("get", 0)));
print("constructors distinct: " + (ints.getConstructor(1) != open.getConstructor(1)));
print("inherited shared: " +
      (Class::forName("Sub").getField("base") == Class::forName("Base<String>").getField("base")));
print("instance view: " + (new Box<Int>(new Int(1)).getClass().getField("value") == a));

// Expected output:
// fields distinct: true true true
// field again: true true
// methods distinct: true true
// method again: true
// constructors distinct: true
// inherited shared: true
// instance view: true
