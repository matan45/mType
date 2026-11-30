// MYT-600: T inferred as Tag from the scalar argument and as Num from the
// `T[]` argument is a conflict.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

function <T> pick(T fallback, T[] items): T {
    return items[0];
}

Num[] a = new Num[1];
pick(new Tag(), a);
