// What an expression has computed before an await is still there after the wait,
// while other calls of the same function are in the middle of theirs.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

class Trio {
    public string text;
    public constructor(int a, int b, int c) { this.text = a + "," + b + "," + c; }
}

class Trace { public static string text = ""; }

function async later(int n): Promise<Int> { await delay(1); return n; }
function mark(string name, int n): int { Trace::text = Trace::text + name + n + " "; return n; }
function join(int a, int b, int c): string { return a + "-" + b + "-" + c; }

function async all(int n): Promise<String> {
    string call = join(mark("a", n), (await later(n + 1)).getValue(), mark("c", n + 2));
    string made = new Trio(n, (await later(n + 1)).getValue(), (await later(n + 2)).getValue()).text;
    int[] row = [n, (await later(n + 1)).getValue(), n + 2];
    int[] target = new int[3];
    target[mark("i", n % 3)] = (await later(n * 7)).getValue();
    int sum = n * 1000 + (await later(n)).getValue() * 10 + (await later(1)).getValue();
    string text = "<" + n + ":" + (await later(n)).getValue() + ">";
    return new String(call + " " + made + " " + row[0] + row[1] + row[2] + " " + target[n % 3] + " " + sum + " " + text);
}

function async main(): Promise<void> {
    Promise<String> one = all(1);
    Promise<String> two = all(2);
    print(Trace::text);
    print((await one).getValue());
    print((await two).getValue());
    print("evaluated once: " + (strLength(Trace::text) == 18));
}

main();
