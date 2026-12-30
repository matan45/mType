// MYT-551 (D2): a constructor looked up through a closed generic (Pair<String,
// Int>) is its own mirror and makes that type; MYT-558: its declaring class is
// that closed view (Pair<String,Int>), as for every member of a closed type.
// Found by types, the type arguments match a parameter declared with a type
// parameter; Class.newInstance() keeps them too.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Pair<A, B> {
    public A first;
    public B second;

    public constructor() {
    }

    public constructor(A first, B second) {
        this.first = first;
        this.second = second;
    }
}

Class closed = Class::forName("Pair<String, Int>");
Constructor ctor = closed.getConstructor(2);
Constructor openCtor = Class::forName("Pair").getConstructor(2);
print("views differ: " + (ctor != openCtor));
print("declared by: " + ctor.getDeclaringClass().getName());

Object[] args = new Object[2];
args[0] = new String("a");
args[1] = new Int(1);
Object made = ctor.newInstance(args);
print("made class: " + made.getClass().getName());
print("same mirror: " + (made.getClass() == closed));
Pair<String, Int> typed = (Pair<String, Int>) made;
print("fields: " + typed.first.getValue() + " " + typed.second.getValue());

Class[] byArguments = [Class::forName("String"), Class::forName("Int")];
print("by type arguments: " + (closed.getConstructor(byArguments) == ctor));
Object empty = closed.newInstance();
print("Class.newInstance: " + empty.getClass().getName());
print("open ctor makes open: " + openCtor.newInstance(args).getClass().getName());

// Expected output:
// views differ: true
// declared by: Pair<String,Int>
// made class: Pair<String,Int>
// same mirror: true
// fields: a 1
// by type arguments: true
// Class.newInstance: Pair<String,Int>
// open ctor makes open: Pair
