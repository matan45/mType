interface Task {
    function async run(): Promise<void>;
}

value class Counter {
    public int n = 0;

    public constructor() { }

    public function addLater(): Promise<void> {
        Task task = async () -> {
            await delay(5);
            this.n++;                       // runs after the method has returned
            print("in the lambda: " + this.n);
        };
        return task.run();
    }
}

Counter counter = new Counter();
await counter.addLater();
print("in the variable: " + counter.n);
