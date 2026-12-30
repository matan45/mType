// MYT-542: a member reached through a subclass, through its declaring class
// or through a listing is the same mirror (one handle per definition, so
// one canonical object: compared with ==).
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

function methodNamed(Method[] methods, string name): Method? {
    for (int i = 0; i < methods.length; i = i + 1) {
        if (methods[i].getName() == name) {
            return methods[i];
        }
    }
    return null;
}

function fieldNamed(Field[] fields, string name): Field? {
    for (int i = 0; i < fields.length; i = i + 1) {
        if (fields[i].getName() == name) {
            return fields[i];
        }
    }
    return null;
}

Class animal = Class::forName("Animal");
Class dog = Class::forName("Dog");

Method speakViaDog = dog.getMethod("speak", 0);
Method speakViaAnimal = animal.getMethod("speak", 0);
print("method via subclass == via parent: " + (speakViaDog == speakViaAnimal));
print("method via declared lookup: " + (animal.getDeclaredMethod("speak", 0) == speakViaDog));
print("method via listing: " + (methodNamed(dog.getMethods(), "speak") == speakViaDog));

Field nameViaDog = dog.getField("name");
print("field via subclass == via parent: " + (nameViaDog == animal.getField("name")));
print("field via listing: " + (fieldNamed(dog.getFields(), "name") == nameViaDog));

print("own and inherited differ: " + (dog.getMethod("fetch", 0) != speakViaDog));

// Expected output:
// method via subclass == via parent: true
// method via declared lookup: true
// method via listing: true
// field via subclass == via parent: true
// field via listing: true
// own and inherited differ: true
