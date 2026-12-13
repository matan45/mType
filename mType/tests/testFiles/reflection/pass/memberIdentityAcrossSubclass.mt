// MYT-542: a member reached through a subclass, through its declaring class
// or through a listing is the same mirror (one handle per definition).
import * from "../../lib/reflect/Class.mt";

class Animal {
    public string name;

    public constructor() {
        this.name = "animal";
    }

    public function speak(): string {
        return "...";
    }
}

class Dog extends Animal {
    public constructor() : super() {
    }

    public function fetch(): string {
        return "ball";
    }
}

function methodNamed(Method[] methods, string name): int {
    for (int i = 0; i < methods.length; i = i + 1) {
        if (methods[i].getName() == name) {
            return methods[i].getNativeHandle();
        }
    }
    return -1;
}

function fieldNamed(Field[] fields, string name): int {
    for (int i = 0; i < fields.length; i = i + 1) {
        if (fields[i].getName() == name) {
            return fields[i].getNativeHandle();
        }
    }
    return -1;
}

Class animal = Class::forName("Animal");
Class dog = Class::forName("Dog");

int speakViaDog = dog.getMethod("speak", 0).getNativeHandle();
int speakViaAnimal = animal.getMethod("speak", 0).getNativeHandle();
print("method via subclass == via parent: " + (speakViaDog == speakViaAnimal));
print("method via declared lookup: " + (animal.getDeclaredMethod("speak", 0).getNativeHandle() == speakViaDog));
print("method via listing: " + (methodNamed(dog.getMethods(), "speak") == speakViaDog));

int nameViaDog = dog.getField("name").getNativeHandle();
print("field via subclass == via parent: " + (nameViaDog == animal.getField("name").getNativeHandle()));
print("field via listing: " + (fieldNamed(dog.getFields(), "name") == nameViaDog));

print("own and inherited differ: " + (dog.getMethod("fetch", 0).getNativeHandle() != speakViaDog));

// Expected output:
// method via subclass == via parent: true
// method via declared lookup: true
// method via listing: true
// field via subclass == via parent: true
// field via listing: true
// own and inherited differ: true
