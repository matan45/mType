// MYT-752: the program has a class T, the name of a type parameter in the library.
import lib "GenericLib";

class T { public constructor() { } }

@EntryPoint
class App {
    public static function main(string[] args): void {
        Caster caster = new PlainCaster();
        Object pears = new Box<Pear>(new Pear());
        Object ofClassT = new Box<T>(new T());
        print(caster.castsToBox(pears, x -> x) + " " + caster.castsToBox(ofClassT, x -> x));
        print(caster.isBox(pears, x -> x) + " " + caster.isBox(ofClassT, x -> x) + " " + caster.isBox<T>(ofClassT, x -> x));
        print((caster.box(x -> x) isClassOf Box<T>) + " " + (caster.box<T>(x -> x) isClassOf Box<T>));
        Box<Pear> box = (Box<Pear>) caster.box(x -> x);
        print(box.item == null);

        print(nameOf(new Badge("a")) + " " + nameOf<Named>(new Badge("b")));
        Badge[] badges = [new Badge("c"), new Badge("d")];
        print(namesOf(badges) + " " + second(new Pear(), new Badge("e")).name);
    }
}
