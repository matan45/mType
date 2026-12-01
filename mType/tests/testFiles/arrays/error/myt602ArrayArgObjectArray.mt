// MYT-602 (1): Object[] is not a covariant sink. `Object[] o = animals` is
// rejected (MYT-137), so passing an Animal[] to an Object[] parameter is too.

class Animal {
    public constructor() {}
}

function size(Object[] xs): int {
    return xs.length;
}

Animal[] animals = new Animal[3];
print(size(animals));
