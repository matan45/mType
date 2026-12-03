// MYT-608: an uncaught cast error names its reason. With the exception
// library loaded the failure is a ClassCastException, and the error text now
// includes its message: "User exception thrown: ClassCastException: Cannot
// cast Cat to Dog: ...". It used to read only "User exception thrown:
// Exception", so fixtures could not pin why the cast failed.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";

class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }
class Cat extends Animal { public constructor() {} }

Animal a = new Cat();
Dog d = (Dog) a;
print(d == null);
