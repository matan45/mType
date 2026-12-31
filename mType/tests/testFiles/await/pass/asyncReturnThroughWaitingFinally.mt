// What a finally block that waits does to the end of the call: the value of the
// return is kept, a return or an exception of the block replaces it, break and
// continue go on where they were going.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

class Trace { public static string text = ""; }
function note(string entry): void { Trace::text = Trace::text + entry + " "; }

function async kept(int n): Promise<Int> {
    try { return n; } finally { n = 99; await delay(1); note("kept"); }
}

function async replaced(int n): Promise<Int> {
    try { return n; } finally { await delay(1); note("replaced"); return n + 1; }
}

function async swallowed(int n): Promise<Int> {
    try { throw new Exception("swallowed"); } finally { await delay(1); note("swallowed"); return n + 2; }
}

function async failsInstead(int n): Promise<Int> {
    try { return n; } finally { await delay(1); note("fails"); throw new Exception("from finally " + n); }
}

function async nested(int n): Promise<String> {
    string text = "";
    try {
        for (int i = 0; i < 5; i++) {
            try {
                try {
                    if (i == 1) { continue; }
                    if (i == 3) { break; }
                    text += i;
                } finally {
                    await delay(1);
                    text += "a";
                }
            } finally {
                text += "b";
                await delay(1);
                text += "c";
            }
        }
        return new String(text + n);
    } finally {
        await delay(1);
        note("nested");
    }
}

function async main(): Promise<void> {
    Promise<Int> a = kept(10);
    Promise<Int> b = replaced(20);
    Promise<Int> c = swallowed(30);
    Promise<Int> d = failsInstead(40);
    Promise<String> e = nested(50);
    note("called");
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue());
    try { print((await d).getValue()); } catch (Exception x) { print(x.getMessage()); }
    print((await e).getValue());
    print(Trace::text);
}

main();
