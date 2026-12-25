// MYT-752 (1): null is no T when the bound of T is no nullable type.
class Animal { public constructor() { } }

function <T> same(T value): T { return value; }
function <T extends Animal> none(T value): T { return same<T>(null); }

print(none<Animal>(new Animal()) == null);
