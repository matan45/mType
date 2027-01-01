// MYT-699: the same without `this`, in a loop
value class Step {
    public int size;
    public constructor(int size) { this.size = size; }
    public function grow(): void { this.size = this.size + 1; }
}

value class Counter {
    public int n;
    public Step step;
    public constructor(int n) { this.n = n; this.step = new Step(1); }
    public function grow(): void { this.n = this.n + 1; }
    public function growTwice(): void { this.grow(); this.grow(); }

    public function async count(): Promise<void> {
        for (int i = 0; i < 3; i++) {
            grow();
            await delay(1);
        }
    }
}

print("not reached");
