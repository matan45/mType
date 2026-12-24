// Two classes of which neither extends the other.
class Cat {}
class Dog {}

Dog dog = new Dog();
Cat cat = new Cat();
switch (dog) {
    case cat: print("never"); break;
}
