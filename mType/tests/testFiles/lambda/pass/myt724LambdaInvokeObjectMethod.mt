// MYT-724: Method.invoke answers Object's methods on a lambda as a call does,
// without running the lambda's body.
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

interface Task { function run(): int; }

Task task = () -> 1;
Object asObject = task;
Class objectClass = Class::forName("Object");
Object[] none = [];
Object[] self = [task];

Object? text = objectClass.getMethod("toString", 0).invoke(task, none);
if (text != null) { print(text.toString() == asObject.toString()); }
Object? same = objectClass.getMethod("equals", 1).invoke(task, self);
if (same != null) { print(same.toString()); }
print(asObject.getClass().getName());
