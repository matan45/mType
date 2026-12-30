// MYT-544: isAssignableFrom follows interfaces transitively — an interface
// another one extends, an interface a superclass implements — and closed
// generics by their arguments; Object accepts every interface.
import * from "../../lib/reflect/Class.mt";

interface Named { }
interface Labeled extends Named { }
interface Holder<T> { }

class Item implements Labeled { }
class Special extends Item { }
class Num { }
class Tag { }
class NumHolder implements Holder<Num> { }

Class named = Class::forName("Named");
print("Named from Labeled: " + named.isAssignableFrom(Class::forName("Labeled")));
print("Named from Item: " + named.isAssignableFrom(Class::forName("Item")));
print("Named from Special: " + named.isAssignableFrom(Class::forName("Special")));
print("Labeled from Named: " + Class::forName("Labeled").isAssignableFrom(named));
print("Item from Named: " + Class::forName("Item").isAssignableFrom(named));
print("Object from Named: " + Class::forName("Object").isAssignableFrom(named));
print("Named from Object: " + named.isAssignableFrom(Class::forName("Object")));
print("Holder<Num> from NumHolder: " + Class::forName("Holder<Num>").isAssignableFrom(Class::forName("NumHolder")));
print("Holder<Tag> from NumHolder: " + Class::forName("Holder<Tag>").isAssignableFrom(Class::forName("NumHolder")));
print("Holder from NumHolder: " + Class::forName("Holder").isAssignableFrom(Class::forName("NumHolder")));
print("Holder from Holder<Num>: " + Class::forName("Holder").isAssignableFrom(Class::forName("Holder<Num>")));

// Expected output:
// Named from Labeled: true
// Named from Item: true
// Named from Special: true
// Labeled from Named: false
// Item from Named: false
// Object from Named: true
// Named from Object: false
// Holder<Num> from NumHolder: true
// Holder<Tag> from NumHolder: false
// Holder from NumHolder: true
// Holder from Holder<Num>: true
