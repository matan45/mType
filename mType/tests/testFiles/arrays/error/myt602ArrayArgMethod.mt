// MYT-602 (1): an array argument to an instance method accepted any array
// ("Any array type is acceptable for array parameter").

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Sink {
    public constructor() {}
    public function take(Num[] a): int { return a.length; }
}

Sink s = new Sink();
Tag[] t = new Tag[2];
print(s.take(t));
