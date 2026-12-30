// MYT-546: Class.getInterfaces() returns Class[] (closed when the clause
// is, raw when it names the class's own type parameter); the declared
// spelling moved to getInterfaceNames(). An interface's are those it extends.
import * from "../../lib/reflect/Class.mt";

interface Named { }
interface Holder<T> { }
interface Labeled extends Named { }
class Num { }

class Item implements Labeled, Holder<Num> { }
class Box<T> implements Holder<T> { }

Class[] itemInterfaces = Class::forName("Item").getInterfaces();
string[] itemNames = Class::forName("Item").getInterfaceNames();
for (int i = 0; i < itemInterfaces.length; i = i + 1) {
    print("Item " + i + ": " + itemNames[i] + " -> " + itemInterfaces[i].getName() +
          " interface=" + itemInterfaces[i].isInterface() + " closed=" + itemInterfaces[i].isClosed());
}
print("Holder<Num> mirror: " + (itemInterfaces[1] == Class::forName("Holder<Num>")));
Class[] boxInterfaces = Class::forName("Box").getInterfaces();
print("Box: " + Class::forName("Box").getInterfaceNames()[0] + " -> " + boxInterfaces[0].getName() +
      " raw=" + (boxInterfaces[0] == Class::forName("Holder")));
Class[] extended = Class::forName("Labeled").getInterfaces();
print("Labeled extends: " + extended[0].getName());
print("Num has none: " + Class::forName("Num").getInterfaces().length);

// Expected output:
// Item 0: Labeled -> Labeled interface=true closed=false
// Item 1: Holder<Num> -> Holder<Num> interface=true closed=true
// Holder<Num> mirror: true
// Box: Holder<T> -> Holder raw=true
// Labeled extends: Named
// Num has none: 0
