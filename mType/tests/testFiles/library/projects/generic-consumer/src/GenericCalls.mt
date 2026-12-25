// MYT-752: the program has a class T, the name of a type parameter in the library.
import lib "GenericLib";

class T { public constructor() { } }

@EntryPoint
class App {
    public static function main(string[] args): void {
        Caster caster = new PlainCaster();
        Object pears = new Box<Pear>(new Pear());
        Object ofClassT = new Box<T>(new T());
        print(caster.castsToBox(pears) + " " + caster.castsToBox(ofClassT));
        print(caster.isBox(pears) + " " + caster.isBox(ofClassT) + " " + caster.isBox<T>(ofClassT));
        print((caster.box() isClassOf Box<T>) + " " + (caster.box<T>() isClassOf Box<T>));
        Box<Pear> box = (Box<Pear>) caster.box();
        print(box.item == null);

        print(nameOf(new Badge("a")) + " " + nameOf<Named>(new Badge("b")));
        Badge[] badges = [new Badge("c"), new Badge("d")];
        print(namesOf(badges) + " " + second(new Pear(), new Badge("e")).name);
    }
}
