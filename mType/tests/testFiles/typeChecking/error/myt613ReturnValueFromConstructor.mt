// MYT-613: a constructor has no value to return.

class Counter {
    public int n;
    public constructor(int start) {
        this.n = start;
        return start;
    }
}

print(new Counter(1).n);

// Expected error: Cannot return a value from a constructor
