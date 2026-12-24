// A class without a constructor cannot create a parent that needs arguments.
class Animal {
    public int legs;
    public constructor(int legs) { this.legs = legs; }
}

abstract class Pet extends Animal { }

print(1);
