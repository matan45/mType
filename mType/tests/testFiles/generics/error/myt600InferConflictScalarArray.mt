// MYT-600, MYT-752: the `T[]` argument says that T is Num, so the Tag does not
// fit.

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
