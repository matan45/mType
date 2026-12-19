// MYT-656: getGenericInterfaces() reads the declared interfaces through the
// receiver's type arguments (Java's getGenericInterfaces); getInterfaces()
// erases what names a type parameter. An interface's are those it extends.
import * from "../../lib/reflect/Class.mt";

interface Holder<H> {
    function held(): H;
}

interface J<X> {
    function j(): X;
}

interface I<Y> extends J<Y> {
    function i(): Y;
}

class Num {
    public constructor() {
    }
}

class Item implements Holder<Num> {
    public function held(): Num { return new Num(); }
}

class Box<T> implements Holder<T>, I<T> {
    public T value;

    public constructor(T value) {
        this.value = value;
    }

    public function held(): T { return this.value; }
    public function j(): T { return this.value; }
    public function i(): T { return this.value; }
}

function names(Class[] types): string {
    string text = "[";
    for (int i = 0; i < types.length; i = i + 1) {
        if (i > 0) {
            text = text + ",";
        }
        text = text + types[i].getName();
    }
    return text + "]";
}

print("Box<Num>: " + names(Class::forName("Box<Num>").getGenericInterfaces()));
print("Box<Num> erased: " + names(Class::forName("Box<Num>").getInterfaces()));
print("Box: " + names(Class::forName("Box").getGenericInterfaces()));
print("Item: " + names(Class::forName("Item").getGenericInterfaces()));
print("I<Num>: " + names(Class::forName("I<Num>").getGenericInterfaces()));
print("I: " + names(Class::forName("I").getGenericInterfaces()));
print("same object: " + (Class::forName("Box<Num>").getGenericInterfaces()[0] == Class::forName("Holder<Num>")));

// Expected output:
// Box<Num>: [Holder<Num>,I<Num>]
// Box<Num> erased: [Holder,I]
// Box: [Holder,I]
// Item: [Holder<Num>]
// I<Num>: [J<Num>]
// I: [J]
// same object: true
