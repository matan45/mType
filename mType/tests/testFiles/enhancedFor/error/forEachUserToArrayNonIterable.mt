// MYT-619: a user toArray() that returns a class which is neither an array
// nor an Iterable. It used to be compiled as an array loop and fail only at
// run time; it is now rejected at compile time like any other non-iterable
// source. Pinned to that message.
class Dog {
    constructor() {
    }
}

class Kennel {
    constructor() {
    }
    public function toArray(): Dog {
        return new Dog();
    }
}

function main(): void {
    Kennel k = new Kennel();
    for (Dog d : k.toArray()) {
        print("unreachable");
    }
}
main();
