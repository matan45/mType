// MYT-608: a failing object cast in a JIT-compiled function throws the
// interpreter's ClassCastException, and the caller catches it. `asDog` is
// compiled after 100 calls; every third call passes a Cat. The JIT used to
// copy the object through unchecked, so every cast "succeeded".
import * from "../../lib/exceptions/Exception.mt";

class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }
class Cat extends Animal { public constructor() {} }

function asDog(Animal a): Dog {
    return (Dog) a;
}

Animal dog = new Dog();
Animal cat = new Cat();
int dogs = 0;
int failed = 0;
string last = "";
for (int r = 0; r < 3000; r = r + 1) {
    Animal a = dog;
    if (r % 3 == 0) { a = cat; }
    try {
        if (asDog(a) != null) { dogs = dogs + 1; }
    } catch (Exception e) {
        failed = failed + 1;
        last = e.getMessage();
    }
}
print(dogs);
print(failed);
print(last);

// Expected output:
// 2000
// 1000
// Cannot cast Cat to Dog: incompatible types in inheritance hierarchy
