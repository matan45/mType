// MYT-699: the store comes after the await in its value
import { Int } from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> { return new Int(5); }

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
        this.n = (await five()).getValue();
    }
}

print("not reached");
