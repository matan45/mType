// MYT-608: an uncaught failing cast in a JIT-compiled function stops the
// script with the cast error, as in the interpreter. `asDog` is compiled
// after 100 calls; the 300th call passes a Cat. The JIT used to pass the Cat
// through, and the script printed 300.
class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }
class Cat extends Animal { public constructor() {} }

function asDog(Animal a): Dog {
    return (Dog) a;
}

Animal dog = new Dog();
Animal cat = new Cat();
int dogs = 0;
for (int r = 0; r < 300; r = r + 1) {
    Animal a = dog;
    if (r == 299) { a = cat; }
    if (asDog(a) != null) { dogs = dogs + 1; }
}
print(dogs);
