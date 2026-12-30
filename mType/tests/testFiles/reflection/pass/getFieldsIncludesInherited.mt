// MYT-538 canary for MYT-542: getFields() lists the public fields of the class
// and of its superclasses, like Java. Today it lists only the class's own
// fields (count 1), although getField(name) does search the parents.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";

class Animal {
    public string name;
    public int legs;
    private int secret;

    public constructor() {
        this.name = "a";
        this.legs = 4;
        this.secret = 1;
    }
}

class Dog extends Animal {
    public string breed;

    public constructor() : super() {
        this.breed = "b";
    }
}

Field[] fields = Class::forName("Dog").getFields();
print("public field count: " + fields.length);
bool sawBreed = false;
bool sawName = false;
bool sawLegs = false;
bool sawSecret = false;
for (int i = 0; i < fields.length; i = i + 1) {
    string n = fields[i].getName();
    if (n == "breed") { sawBreed = true; }
    if (n == "name") { sawName = true; }
    if (n == "legs") { sawLegs = true; }
    if (n == "secret") { sawSecret = true; }
}
print("has breed: " + sawBreed);
print("has name: " + sawName);
print("has legs: " + sawLegs);
print("has secret: " + sawSecret);

// Expected output:
// public field count: 3
// has breed: true
// has name: true
// has legs: true
// has secret: false
