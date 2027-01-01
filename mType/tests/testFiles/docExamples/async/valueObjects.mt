value class Counter {
    public int n;

    public constructor(int n) {
        this.n = n;
    }

    public function async next(): Promise<Counter> {
        this.n++;                           // before the first wait: the caller gets it
        await delay(5);
        // this.n++;                        // compile error: the change would be lost
        return new Counter(this.n + 1);     // a later result is returned
    }
}

Counter counter = new Counter(1);
Promise<Counter> later = counter.next();
print(counter.n);
counter = await later;
print(counter.n);
