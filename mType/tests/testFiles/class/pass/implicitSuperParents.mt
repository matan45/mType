// Parents that a constructor without super(...) can create: with a constructor
// without parameters beside others, without any, generic, abstract, and one
// that calls its own parent.
import * from "../../lib/exceptions/Exception.mt";

class Animal {
    public string name;
    public int legs = 4;
    public constructor(string name) { this.name = name; }
    public constructor() { this.name = "nobody"; }
}
class Dog extends Animal { }
class Puppy extends Dog {
    public int weeks;
    public constructor(int weeks) { this.weeks = weeks; }
}

class Plain { public int size = 3; }
class Sized extends Plain { public constructor(int more) { this.size = this.size + more; } }

class Holder<T> {
    public T? value;
    public int count;
    public constructor(T value) { this.value = value; this.count = 1; }
    public constructor() { this.count = 7; }
}
class Pets extends Holder<Dog> { }

abstract class Shape {
    public string kind;
    public constructor(string kind) { this.kind = kind; }
}
abstract class Round extends Shape {
    public constructor() : super("round") { }
}
class Disc extends Round { }

class Refused extends Exception { }

Puppy puppy = new Puppy(6);
print(puppy.name + " " + puppy.legs + " " + puppy.weeks);
print(new Dog().name);
print(new Sized(2).size);
print(new Pets().count);
print(new Disc().kind);
try { throw new Refused(); } catch (Refused e) { print(e.getMessage()); }
