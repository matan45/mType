// Error: MYT-651 - an async interface method returns Promise<T>, as an async
// class method does.
interface Worker {
    function async run(): int;
}

print("unreachable");
