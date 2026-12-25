// Test: calling an interface method on a nullable interface receiver
// without a null check must fail at compile time.

interface Speakable {
    function speak(): string;
}

class Dog implements Speakable {
    public function speak(): string {
        return "woof";
    }
}

function find(): Speakable? { return new Dog(); }
Speakable? maybe = find();
print(maybe.speak());
