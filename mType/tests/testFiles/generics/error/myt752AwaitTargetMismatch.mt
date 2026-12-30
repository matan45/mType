// MYT-752: the awaited value has the type of what the promise holds.
import * from "../../lib/primitives/Int.mt";
class Animal { public constructor() { } public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() : super() { } @Override public function name(): string { return "dog"; } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
function async <T> boxOf(T one): Promise<Box<T>> { return new Box<T>(one); }
function async main(): Promise<Int> {
    Box<Int> wrong = await boxOf(new Dog());
    return new Int(1);
}
await main();
