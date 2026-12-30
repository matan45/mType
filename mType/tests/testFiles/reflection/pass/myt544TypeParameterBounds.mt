// MYT-544: a type parameter is a Class mirror (isTypeParameter()) named as
// declared. T of Box and T of Shelf share the name, not the mirror; asking
// again gives the same mirror. getBounds(): [Object] when none is declared,
// the declared bound otherwise, the raw bound when it names the parameter
// itself (`T extends Rankable<T>` gives Rankable).
import * from "../../lib/reflect/Class.mt";

interface Measured {
    function size(): int;
}

interface Rankable<R> {
    function rank(): int;
}

class Box<T> { }
class Shelf<T extends Measured> { }
class Ladder<T extends Rankable<T>> { }

Class[] boxParams = Class::forName("Box").getTypeParameters();
Class[] shelfParams = Class::forName("Shelf").getTypeParameters();
Class boxT = boxParams[0];
Class shelfT = shelfParams[0];
print("Box T: " + boxT.getName() + " " + boxT.isTypeParameter());
print("Shelf T: " + shelfT.getName() + " " + shelfT.isTypeParameter());
print("distinct declarers: " + (boxT != shelfT));
print("same mirror again: " + (boxT == Class::forName("Box").getTypeParameters()[0]));
Class[] closedParams = Class::forName("Box<Measured>").getTypeParameters();
print("closed Box shares T: " + (boxT == closedParams[0]));

Class[] unbounded = boxT.getBounds();
print("Box T bounds: " + unbounded.length + " " + unbounded[0].getName());
Class[] bounded = shelfT.getBounds();
print("Shelf T bounds: " + bounded.length + " " + bounded[0].getName() + " " + bounded[0].isInterface());
Class[] selfBound = Class::forName("Ladder").getTypeParameters()[0].getBounds();
print("Ladder T bound: " + selfBound[0].getName() + " closed=" + selfBound[0].isClosed());
print("class bounds: " + Class::forName("Box").getBounds().length);
print("Object from T: " + Class::forName("Object").isAssignableFrom(boxT));
print("Measured from Shelf T: " + Class::forName("Measured").isAssignableFrom(shelfT));
print("T from Object: " + boxT.isAssignableFrom(Class::forName("Object")));

// Expected output:
// Box T: T true
// Shelf T: T true
// distinct declarers: true
// same mirror again: true
// closed Box shares T: true
// Box T bounds: 1 Object
// Shelf T bounds: 1 Measured true
// Ladder T bound: Rankable closed=false
// class bounds: 0
// Object from T: true
// Measured from Shelf T: true
// T from Object: false
