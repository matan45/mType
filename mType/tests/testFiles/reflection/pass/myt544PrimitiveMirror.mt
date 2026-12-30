// MYT-544: int, float, bool, string and void are Class mirrors: one per
// type, isPrimitive(), public final abstract (as in Java), no members,
// assignable only from themselves (no boxing: int is not Int), and not
// instantiable.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Modifier.mt";

Class intType = Class::forName("int");
print(intType.getName() + " " + intType.isPrimitive() + " " + (intType == Class::forName(" int ")));
print(Class::forName("float").getName() + " " + Class::forName("bool").getName() + " " +
      Class::forName("string").getName() + " " + Class::forName("void").getName());
print("void is primitive: " + Class::forName("void").isPrimitive());
print("int is interface: " + intType.isInterface());
print("int is array: " + intType.isArray());
print("int is value class: " + intType.isValueClass());
print("int modifiers: " + Modifier::toString(intType.getModifiers()));
print("int from int: " + intType.isAssignableFrom(Class::forName("int")));
print("int from float: " + intType.isAssignableFrom(Class::forName("float")));
print("Object from int: " + Class::forName("Object").isAssignableFrom(intType));
print("int methods: " + intType.getMethods().length);
print("int superclass is null: " + (intType.getSuperclass() == null));
print("int is not null: " + intType.isInstance(null));

// Expected output:
// int true true
// float bool string void
// void is primitive: true
// int is interface: false
// int is array: false
// int is value class: false
// int modifiers: public final abstract
// int from int: true
// int from float: false
// Object from int: false
// int methods: 0
// int superclass is null: true
// int is not null: false
