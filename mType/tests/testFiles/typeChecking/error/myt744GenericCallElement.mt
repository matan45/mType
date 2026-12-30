// MYT-744: a call whose type arguments are inferred has a type before it is compiled.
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

function <T> same(T value): T { return value; }
Cat[] cats = new Cat[1];
cats[0] = same(new Dog());
