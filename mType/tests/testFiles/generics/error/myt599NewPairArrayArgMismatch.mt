// MYT-599: the declared and constructed type arguments differ in their second
// argument while the first (an array) matches. Comparing only the text before
// the first `[]` ("Pair<Num") would accept this, so every argument is compared.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Pair<A, B> {
    private A first;
    private B second;
    public constructor(A first, B second) {
        this.first = first;
        this.second = second;
    }
}

Num[] a = new Num[1];
Pair<Num[], Num> p = new Pair<Num[], Tag>(a, new Tag());
print("unreachable");
