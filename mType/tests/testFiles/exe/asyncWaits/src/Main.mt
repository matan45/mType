// MYT-686: a standalone program whose main is async and waits for calls that
// overlap; a call nobody awaits still runs to its end after main.
import * from "primitives/Int.mt";

function async slow(string name, int ms): Promise<Int> {
    print(name + " starts");
    await delay(ms);
    print(name + " ends");
    return new Int(ms);
}

function async background(): Promise<void> {
    await delay(120);
    print("background ends");
}

@EntryPoint
class App {
    public static function async main(string[] args): Promise<void> {
        background();
        Promise<Int> first = slow("long", 60);
        Promise<Int> second = slow("short", 5);
        print("main goes on");
        int sum = (await first).getValue() + (await second).getValue();
        print("sum " + sum);
        print("main ends");
    }
}
