// MYT-604 (1): a field initializer `= null` on a field not declared `?`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Holder {
    public Num n = null;
    public constructor() {}
}

Holder h = new Holder();
