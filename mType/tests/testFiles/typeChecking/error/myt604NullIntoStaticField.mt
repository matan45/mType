// MYT-604 (1): `C::F = null` into a static field not declared `?`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Registry {
    public static Num current = new Num(1);
}

Registry::current = null;
