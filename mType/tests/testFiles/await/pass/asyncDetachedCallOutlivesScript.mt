// MYT-696: the program ends when it has no work left, not when the script ends:
// a call nobody awaits runs to its end, and so does one that it starts after
// the script has ended. Only one timer runs at a time: the order is no race.
import { Int } from "../../lib/primitives/Int.mt";

function async background(string name, int rounds): Promise<void> {
    for (int i = 1; i <= rounds; i++) {
        await delay(20);
        print(name + " " + i);
    }
}

function async parent(): Promise<void> {
    await delay(1);
    background("child", 2);
    print("parent ends");
}

parent();
print("script ends");
