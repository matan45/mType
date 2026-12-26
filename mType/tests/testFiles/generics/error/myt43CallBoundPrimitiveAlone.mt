// MYT-43: so is one whose box class is not imported.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
function <T extends Animal> keep(T one): T { return one; }
print(keep(new Dog()) == null);
print(keep("text") == null);
