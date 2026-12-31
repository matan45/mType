// Conditions, switch, conditional expressions and loops whose value really
// waits, in two calls that overlap.
import { Int } from "../../lib/primitives/Int.mt";
import { Bool } from "../../lib/primitives/Bool.mt";
import { String } from "../../lib/primitives/String.mt";

function async later(int n): Promise<Int> { await delay(1); return n; }
function async less(int a, int b): Promise<Bool> { await delay(1); return a < b; }

function async walk(int n): Promise<String> {
    string text = "" + n + ":";
    int i = 0;
    while ((await less(i, n)).getValue()) {
        switch ((await later(i)).getValue()) {
            case 0: text += "zero "; break;
            case 1: text += "one "; await delay(1); text += "more ";
            case 2: text += "two "; break;
            default: text += "many "; break;
        }
        i++;
    }
    text += (await less(n, 3)).getValue() ? "small" + (await later(n)).getValue() : "big" + (await later(-n)).getValue();
    if (n > 0 && (await less(n, 2)).getValue()) { text += " below"; } else { text += " above"; }
    if (n > 2 || (await less(1, n)).getValue()) { text += " two or more"; }
    do { i = i - (await later(2)).getValue(); } while (i > 0);
    return new String(text + " " + i);
}

function async main(): Promise<void> {
    Promise<String> one = walk(1);
    Promise<String> four = walk(4);
    print((await four).getValue());
    print((await one).getValue());
}

main();
