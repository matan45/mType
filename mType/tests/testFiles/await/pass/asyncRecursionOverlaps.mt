// An async function that calls itself twice before it awaits: all leaves wait
// at the same time.
import { Int } from "../../lib/primitives/Int.mt";

class Flight {
    public static int now = 0;
    public static int most = 0;
}

function async fib(int n): Promise<Int> {
    if (n < 2) {
        Flight::now = Flight::now + 1;
        if (Flight::now > Flight::most) { Flight::most = Flight::now; }
        await delay(1);
        Flight::now = Flight::now - 1;
        return n;
    }
    Promise<Int> left = fib(n - 1);
    Promise<Int> right = fib(n - 2);
    return (await left).getValue() + (await right).getValue();
}

function async sumTo(int n): Promise<Int> {
    if (n == 0) { await delay(1); return 0; }
    return n + (await sumTo(n - 1)).getValue();
}

function async main(): Promise<void> {
    Promise<Int> number = fib(12);
    print("leaves waiting: " + Flight::now);
    print((await number).getValue() + ", most at once: " + Flight::most);
    print((await sumTo(400)).getValue());
}

main();
