// MYT-731: a class and bound of another module.
import * from "imported/myt731Bounded.mt";
class Pear { }
print("unreachable");
BoundedBox<Pear> b = new BoundedBox<Pear>();
