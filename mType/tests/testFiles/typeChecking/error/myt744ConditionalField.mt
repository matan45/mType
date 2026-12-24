// MYT-744: each branch of a conditional is checked at its own place.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

interface Shape { function area(): int; }
class Animal {}
class Dog extends Animal implements Shape { public function area(): int { return 1; } }
class Cat extends Animal implements Shape { public function area(): int { return 2; } }
class Car implements Shape { public function area(): int { return 3; } }
interface Op { function run(int a): int; }

function on(): bool { return true; }
function off(): bool { return false; }

class Home {
    public Cat cat;
    public constructor() { this.cat = on() ? new Cat() : new Dog(); }
}
