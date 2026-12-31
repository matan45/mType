// A string that grows across waits, by += and by interpolation, in calls that
// overlap; a field of the object as well.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

// Waits that end one after the other: who waits for the same one goes on in the
// order of waiting, however long the machine takes in between.
class Rounds {
    public Promise<void>[] all;
    public constructor(int count) {
        this.all = new Promise<void>[count];
        this.all[0] = delay(5);
        for (int i = 1; i < count; i++) { this.all[i] = Rounds::after(this.all[i - 1]); }
    }
    private static function async after(Promise<void> before): Promise<void> { await before; await delay(1); }
}

class Writer {
    public string text = "";
    public function async write(Rounds rounds, string word, int times): Promise<String> {
        string mine = "";
        for (int i = 0; i < times; i++) {
            mine += word;
            this.text += $"[{word}{i}]";
            await rounds.all[i];
            mine += $"{i}:{(await this.half(i)).getValue()} ";
        }
        return new String(mine);
    }
    private function async half(int n): Promise<Int> { return n / 2; }
}

function async main(): Promise<void> {
    Rounds rounds = new Rounds(3);
    Writer writer = new Writer();
    Promise<String> a = writer.write(rounds, "a", 3);
    Promise<String> b = writer.write(rounds, "b", 3);
    print((await a).getValue() + "| " + (await b).getValue());
    print(writer.text);
}

main();
