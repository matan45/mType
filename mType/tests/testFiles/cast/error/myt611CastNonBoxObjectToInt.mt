// MYT-611: `(int)` of an object that is not an Int box names the object's
// class in the error.
class Dog { public constructor() {} }

Object o = new Dog();
int x = (int) o;
print(x);
