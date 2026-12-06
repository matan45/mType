// MYT-630 item 1: a generic class implements an interface whose method type
// parameter has the class's parameter's name (`T`) under another name of its
// own (`M`). The call's type argument binds M; the class's T keeps the
// receiver's binding. Staged under the interface's name it shadowed the class
// binding (and left M unbound).
interface Picker {
    function <T> pick(Object o): string;
}
class Holder<T> implements Picker {
    public T held;
    public constructor(T held) { this.held = held; }
    public function <M> pick(Object o): string {
        return "method " + (o isClassOf M) + " class " + (this.held isClassOf T);
    }
}
class Dog { public constructor() { } }
class Cat { public constructor() { } }

Picker p = new Holder<Dog>(new Dog());
print(p.pick<Cat>(new Cat()));
print(p.pick<Cat>(new Dog()));

// Expected output:
// method true class true
// method false class true
