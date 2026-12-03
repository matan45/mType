// MYT-608: an overloaded call with a subclass argument resolves by
// inheritance for any class name. Overload resolution read inheritance from
// the type catalog, which only records the built-ins (Int -> Object), so
// `categorize(new Puppy(), 42)` reported "no matching overload"; only
// single-letter classes worked, by being mistaken for type parameters.
class Animal { constructor() {} }
class Dog extends Animal { constructor() {} }
class Puppy extends Dog { constructor() {} }

function categorize(Animal obj, int x): string { return "int " + x; }
function categorize(Animal obj, string s): string { return "string " + s; }

function closest(Animal a): string { return "Animal"; }
function closest(Dog d): string { return "Dog"; }

print(categorize(new Puppy(), 42));
print(categorize(new Puppy(), "hi"));
print(closest(new Puppy()));
print(closest(new Animal()));

// Expected output:
// int 42
// string hi
// Dog
// Animal
