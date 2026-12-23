// MYT-718: the import-free call on a hot path, past the JIT thresholds.
class A {
    public constructor() {}
}

class B extends A {
    public constructor(): super() {}
}

function total(A a, int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        if (a.getClass().getName() == "B") {
            sum += 1;
        }
    }
    return sum;
}

print(total(new A(), 20000));
print(total(new B(), 20000));
