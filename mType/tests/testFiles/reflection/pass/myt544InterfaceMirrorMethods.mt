// MYT-544: an interface mirror lists its methods — its own with
// getDeclaredMethods(), and with getMethods() the ones it inherits — each
// declared by its own interface, public and abstract; invoke runs the
// receiver's implementation. An interface has no fields, constructors or
// superclass; getInterfaces() gives the interfaces it extends.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Modifier.mt";

interface Named {
    function name(): string;
}

interface Scorer extends Named {
    function score(int bonus): int;
}

class Player implements Scorer {
    public function name(): string { return "ada"; }
    public function score(int bonus): int { return 40 + bonus; }
}

Class scorer = Class::forName("Scorer");
print("isInterface: " + scorer.isInterface());
print("declared methods: " + scorer.getDeclaredMethods().length);
print("all methods: " + scorer.getMethods().length);

Method score = scorer.getMethod("score", 1);
print("score declared by: " + score.getDeclaringClass().getName());
print("name declared by: " + scorer.getMethod("name", 0).getDeclaringClass().getName());
print("score abstract: " + score.isAbstract());
print("score public: " + score.isPublic());
print("same mirror: " + (score == scorer.getDeclaredMethod("score", 1)));

Object[] args = new Object[1];
args[0] = new Int(2);
print("invoke: " + score.invoke(new Player(), args));

Class[] parents = scorer.getInterfaces();
print("extends: " + parents.length + " " + parents[0].getName());
print("fields: " + scorer.getFields().length);
print("constructors: " + scorer.getConstructors().length);
print("superclass is null: " + (scorer.getSuperclass() == null));
print("interface bit: " + Modifier::isInterface(scorer.getModifiers()));
print("abstract: " + scorer.isAbstract());

// Expected output:
// isInterface: true
// declared methods: 1
// all methods: 2
// score declared by: Scorer
// name declared by: Named
// score abstract: true
// score public: true
// same mirror: true
// invoke: 42
// extends: 1 Named
// fields: 0
// constructors: 0
// superclass is null: true
// interface bit: true
// abstract: true
