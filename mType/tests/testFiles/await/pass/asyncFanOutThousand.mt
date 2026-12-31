// A thousand calls wait at once, and each has its own locals when it goes on.
import { Int } from "../../lib/primitives/Int.mt";

class Flight {
    public static int now = 0;
    public static int most = 0;
}

function async unit(int i): Promise<Int> {
    int square = i * i;
    Flight::now = Flight::now + 1;
    if (Flight::now > Flight::most) { Flight::most = Flight::now; }
    await delay(1 + i % 3);
    Flight::now = Flight::now - 1;
    return square - i;
}

function async main(): Promise<void> {
    Promise<Int>[] units = new Promise<Int>[1000];
    for (int i = 0; i < 1000; i++) { units[i] = unit(i); }
    print("most at once: " + Flight::most);
    int wrong = 0;
    int sum = 0;
    for (int i = 999; i >= 0; i--) {
        int got = (await units[i]).getValue();
        if (got != i * i - i) { wrong = wrong + 1; }
        sum = sum + got;
    }
    print("wrong " + wrong + ", sum " + sum + ", still waiting " + Flight::now);
}

main();
