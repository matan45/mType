// Without a bound, a `T` has the methods of Object only, also when every type
// argument of the program happens to have the method.
class Animal { public function speak(): string { return "..."; } }

function <T> talk(T one): string { return one.speak(); }

print(talk<Animal>(new Animal()));
