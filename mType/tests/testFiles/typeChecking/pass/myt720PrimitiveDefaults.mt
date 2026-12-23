// MYT-720: a primitive declared without a value starts as its default, like a
// field or an array element. It held null ("Invalid binary operation").
interface Counter { function next(int by): int; }

int gi;
float gf;
bool gb;
string gs;
print(gi + 1);
print(gf + 0.5);
print(!gb);
print("[" + gs + "]");

function locals(): string {
    int i;
    float f;
    bool b;
    string s;
    i++;
    s += "a";
    return s + i + (f + 1.5) + b;
}

class Box {
    public function local(): int {
        int n;
        n = n + 2;
        return n;
    }
}

print(locals());
print(new Box().local());

Counter counter = by -> {
    int total;
    total = total + by;
    return total;
};
print(counter.next(4));

// Declared again in every iteration: it starts over.
for (int i = 0; i < 3; i++) {
    int fresh;
    fresh = fresh + i;
    print(fresh);
}
