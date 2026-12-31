// Hot loops that start calls which wait: the loop does not stop for them, in a
// function and at the top level, and each call runs once.
import { Int } from "../../lib/primitives/Int.mt";

class Effects {
    public static int started = 0;
    public static int ended = 0;
}

function async step(int i): Promise<Int> {
    Effects::started = Effects::started + 1;
    if (i % 500 == 499) { await delay(1); }
    Effects::ended = Effects::ended + 1;
    return i;
}

function async loop(int n): Promise<Int> {
    Promise<Int> last = step(0);
    int waiting = 0;
    for (int i = 1; i < n; i++) {
        last = step(i);
        if (Effects::started - Effects::ended > waiting) { waiting = Effects::started - Effects::ended; }
    }
    int during = Effects::ended;
    int value = (await last).getValue();
    print("loop: started " + Effects::started + ", ended " + during + ", most waiting " + waiting + ", last " + value);
    return value;
}

await loop(3000);
print("ended " + Effects::ended);

Effects::started = 0;
Effects::ended = 0;
int mostWaiting = 0;
for (int i = 0; i < 3000; i++) {
    step(i);
    int waiting = Effects::started - Effects::ended;
    if (waiting > mostWaiting) { mostWaiting = waiting; }
}
print("top level: started " + Effects::started + ", ended " + Effects::ended + ", most waiting " + mostWaiting);
await delay(40);
print("ended " + Effects::ended);
