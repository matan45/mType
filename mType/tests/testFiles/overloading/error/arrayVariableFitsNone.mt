// Dog[] is neither a Pet[] nor an Object[].
class Pet { public constructor() { } }
class Dog extends Pet { public constructor() : super() { } }
function kind(Pet[] pets): string { return "Pet[]"; }
function kind(Object[] values): string { return "Object[]"; }

Dog[] dogs = [new Dog()];
print(kind(dogs));
