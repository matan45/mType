// MYT-557: an element of a subclass, or of a class implementing the
// component interface, can be stored in an array made for the base type,
// from Array::newInstance and from a compiled `new Animal[n]`, below and
// above 16 elements (where the interpreter keeps the objects of one class in
// columns, MYT-378): each stored object keeps its class and its own fields.
import * from "../../lib/reflect/Array.mt";

interface Pet {
    function name(): string;
}

class Animal {
    public string name;

    public constructor(string name) {
        this.name = name;
    }
}

class Dog extends Animal {
    public string breed;

    public constructor(string name, string breed) : super(name) {
        this.breed = breed;
    }
}

class Cat implements Pet {
    public constructor() { }

    public function name(): string {
        return "cat";
    }
}

function fill(Animal[] herd): void {
    for (int i = 0; i < herd.length; i = i + 1) {
        if (i % 2 == 0) {
            Array::set(herd, i, new Dog("d" + i, "lab"));
        } else {
            Array::set(herd, i, new Animal("a" + i));
        }
    }
}

function check(string label, Animal[] herd): void {
    int size = herd.length;
    Object dog = herd[size - 2];
    Object animal = herd[size - 1];
    string breed = "";
    if (dog isClassOf Dog) {
        Dog d = (Dog) dog;
        breed = d.breed;
    }
    print(label + " " + size + ": dog=" + (dog isClassOf Dog) + " breed=" + breed + " name=" +
          herd[size - 2].name + ", animal=" + (animal isClassOf Dog) + " name=" + herd[size - 1].name);
}

int[] sizes = [4, 16, 40];
for (int size : sizes) {
    Animal[] made = (Animal[]) Array::newInstance(Class::forName("Animal"), size);
    fill(made);
    check("newInstance", made);
    Animal[] compiled = new Animal[size];
    fill(compiled);
    check("compiled", compiled);
}

Dog rex = new Dog("rex", "collie");
Animal[] kept = (Animal[]) Array::newInstance(Class::forName("Animal"), 20);
Array::set(kept, 7, rex);
print("same object: " + (kept[7] == rex));

Pet[] pets = (Pet[]) Array::newInstance(Class::forName("Pet"), 20);
Array::set(pets, 3, new Cat());
print("interface component: " + pets[3].name());

// Expected output:
// newInstance 4: dog=true breed=lab name=d2, animal=false name=a3
// compiled 4: dog=true breed=lab name=d2, animal=false name=a3
// newInstance 16: dog=true breed=lab name=d14, animal=false name=a15
// compiled 16: dog=true breed=lab name=d14, animal=false name=a15
// newInstance 40: dog=true breed=lab name=d38, animal=false name=a39
// compiled 40: dog=true breed=lab name=d38, animal=false name=a39
// same object: true
// interface component: cat
