// MYT-550: a Method of a base class invoked on a subclass instance runs the
// override, as in Java and C# (also two levels down, and for a subclass of a
// generic base that overrides with the type argument substituted).
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Animal {
    public constructor() { }

    public function speak(): string {
        return "...";
    }

    public function greet(string who): string {
        return "animal greets " + who;
    }
}

class Dog extends Animal {
    public constructor() : super() { }

    public function speak(): string {
        return "woof";
    }

    public function greet(string who): string {
        return "dog greets " + who;
    }
}

class Puppy extends Dog {
    public constructor() : super() { }

    public function speak(): string {
        return "yip";
    }
}

class Holder<T> {
    public constructor() { }

    public function describe(T item): string {
        return "holder";
    }
}

class IntHolder extends Holder<Int> {
    public constructor() : super() { }

    public function describe(Int item): string {
        return "int holder " + item.getValue();
    }
}

Object[] none = new Object[0];
Method speak = Class::forName("Animal").getMethod("speak", 0);
print("Animal: " + speak.invoke(new Animal(), none));
print("Dog: " + speak.invoke(new Dog(), none));
print("Puppy: " + speak.invoke(new Puppy(), none));

Object[] who = new Object[1];
who[0] = new String("Rex");
Method greet = Class::forName("Animal").getMethod("greet", 1);
print("Puppy greets: " + greet.invoke(new Puppy(), who));

Object[] item = new Object[1];
item[0] = new Int(7);
Method describe = Class::forName("Holder").getMethod("describe", 1);
print("generic base: " + describe.invoke(new Holder<Int>(), item));
print("generic override: " + describe.invoke(new IntHolder(), item));

// Expected output:
// Animal: ...
// Dog: woof
// Puppy: yip
// Puppy greets: dog greets Rex
// generic base: holder
// generic override: int holder 7
