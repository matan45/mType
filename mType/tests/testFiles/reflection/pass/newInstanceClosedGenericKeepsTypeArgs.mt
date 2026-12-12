// MYT-538 canary for MYT-551: an object made through the constructor of a
// closed generic mirror (Box<Int>) keeps its type arguments. Today
// __reflect_newInstanceWithArgs creates the object by its raw class name, so
// it reports Box and is not closed.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Box.mt";

Constructor ctor = Class::forName("Box<Int>").getConstructor(1);
Object[] args = new Object[1];
args[0] = new Int(7);
Object made = ctor.newInstance(args);
Class mc = made.getClass();
print("made class: " + mc.getName());
print("closed: " + mc.isClosed());

// Expected output:
// made class: Box<Int>
// closed: true
