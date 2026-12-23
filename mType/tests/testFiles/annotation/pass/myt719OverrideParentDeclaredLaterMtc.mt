// MYT-719: from a .mtc, @Override was checked while the parent, declared
// after its child, was not linked and filled yet.
class Child extends Parent {
    public constructor() : super() { }

    @Override
    public function id(): string {
        return "child of " + super.id();
    }
}

class Parent {
    public constructor() { }

    public function id(): string {
        return "parent";
    }
}

print(new Child().id());
