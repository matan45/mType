// MYT-543: a closed generic type has one canonical Class: Class::forName("Box<Int>"),
// new Box<Int>(..).getClass() and the spelling "Box< Int >" all return the
// same object; the open Box is a different one; a type argument is the
// canonical Class of that type.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Box.mt";

Class closed = Class::forName("Box<Int>");
Box<Int> box = new Box<Int>(7);

print("forName == getClass(): " + (closed == box.getClass()));
print("spacing ignored: " + (closed == Class::forName("Box< Int >")));
print("open != closed: " + (Class::forName("Box") != closed));
print("type argument: " + (closed.getTypeArguments()[0] == Class::forName("Int")));
print("type arguments repeat: " + (closed.getTypeArguments()[0] == closed.getTypeArguments()[0]));
print("name: " + closed.getName());

// Expected output:
// forName == getClass(): true
// spacing ignored: true
// open != closed: true
// type argument: true
// type arguments repeat: true
// name: Box<Int>
