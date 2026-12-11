// Error: a cast to a sibling class fails at run time. (MYT-611: this fixture
// used `fn`, `let` and `as`, none of which is mType syntax, and failed at
// parse time.)
class Parent {
    public constructor() {}
    public function getName(): string { return "Parent"; }
}

class ChildA extends Parent {
    public constructor() {}
    public function getName(): string { return "ChildA"; }
}

class ChildB extends Parent {
    public constructor() {}
    public function getName(): string { return "ChildB"; }
}

ChildA childA = new ChildA();
Parent parent = (Parent) childA;      // Upcast OK
ChildB childB = (ChildB) parent;      // Runtime error: a ChildA is not a ChildB
print(childB.getName());
