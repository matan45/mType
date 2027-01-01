// Pairs of objects that refer to each other, made in a function and in a loop.
// The constructor of Plain only copies its parameter, the one of Built runs code.
class Plain {
    public Plain? other = null;
    public int n;
    public constructor(int n) { this.n = n; }
}

class Built {
    public Built? other = null;
    public int n;
    public constructor(int n) {
        int half = n / 2;
        this.n = half + half + n % 2;
    }
}

function plainPair(int i): int {
    Plain a = new Plain(i);
    Plain b = new Plain(i + 1);
    a.other = b;
    b.other = a;
    return a.n;
}

function builtPair(int i): int {
    Built a = new Built(i);
    Built b = new Built(i + 1);
    a.other = b;
    b.other = a;
    return a.n;
}

function plainCalls(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) { sum = sum + plainPair(i); }
    return sum;
}

function builtCalls(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) { sum = sum + builtPair(i); }
    return sum;
}

function plainLoop(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        Plain a = new Plain(i);
        Plain b = new Plain(i + 1);
        a.other = b;
        b.other = a;
        sum = sum + a.n;
    }
    return sum;
}

function builtLoop(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) {
        Built a = new Built(i);
        Built b = new Built(i + 1);
        a.other = b;
        b.other = a;
        sum = sum + a.n;
    }
    return sum;
}

// What short() gives is dropped at once: the next object takes its place.
function short(int n): Plain { return new Plain(n); }

function reusedPair(int i): int { return short(i).n + plainPair(i) - i; }

function reusedCalls(int count): int {
    int sum = 0;
    for (int i = 0; i < count; i++) { sum = sum + reusedPair(i); }
    return sum;
}

function link(Plain a, Plain b): void {
    a.other = b;
    b.other = a;
}
