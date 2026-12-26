function add(int a, int b): int {
    return a + b;
}

function factorial(int n): int {
    if (n < 2) { return 1; }
    return n * factorial(n - 1);
}

class Counter {
    private int count;

    public constructor() {
        this.count = 0;
    }

    public function next(): int {
        return ++this.count;
    }
}

int sum = 0;
for (int i = 0; i < 3; i++) {
    sum = add(sum, i);
    sum = add(sum, 1);
}
int f = factorial(3);
print(sum + " " + f);
