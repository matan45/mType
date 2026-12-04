// MYT-611: a variable element of a sibling class does not fit. `[new Cat(),
// dog]` used to be accepted for a Cat[] because only literals made entirely
// of `new` expressions were checked element by element.
class Animal { public constructor() {} public function name(): string { return "animal"; } }
class Dog extends Animal { public constructor() {} public function name(): string { return "dog"; } }
class Cat extends Animal { public constructor() {} public function name(): string { return "cat"; } }
class Thing { public constructor() {} }

Dog dog = new Dog();
Cat[] cats = [new Cat(), dog];
print("unreachable");
