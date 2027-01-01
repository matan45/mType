// MYT-694: a call that waited in compiled code remembers where it was made. An
// exception it throws later names the calls and lines that it does when the
// interpreter runs everything: from compiled code, from a function that has no
// call frame there, and from a compiled loop.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

// Waits from round 120 on, then throws.
function async leaf(int i): Promise<Int> {
    int k = i;
    if (i >= 120) {
        await delay(0);
        throw new Exception("leaf " + k);
    }
    return new Int(i);
}

function async mid(int i): Promise<Int> {
    Int v = await leaf(i);
    return new Int(v.getValue() + 1);
}

// Not async: it has returned when the exception is thrown.
function start(int i): Promise<Int> {
    Promise<Int> p = leaf(i);
    return p;
}

class Svc {
    public function async run(int i): Promise<Int> {
        Promise<Int> p = start(i);
        return await p;
    }

    public static function async twice(int i): Promise<Int> {
        int s = 0;
        for (int j = 0; j < 2; j++) { s = s + (await mid(i)).getValue(); }
        return new Int(s);
    }
}

// The trace without the directory of this file.
function places(string trace): string {
    string file = "jitAwaitTraces.mt";
    string result = "";
    string rest = trace;
    int at = rest.indexOf(file);
    while (at >= 0) {
        string before = rest.substring(0, at);
        int open = before.indexOf("(");
        if (open >= 0) { result = result + before.substring(0, open) + "("; }
        rest = rest.substring(at + file.length(), rest.length() - at - file.length());
        int end = rest.indexOf("\n");
        if (end < 0) { end = rest.length(); }
        result = result + rest.substring(0, end);
        rest = rest.substring(end, rest.length() - end);
        at = rest.indexOf(file);
    }
    return result;
}

function show(string label, Exception e): void {
    print(label + ": " + e.getMessage());
    print(places(e.getStackTrace()));
}

function async guarded(int i, int kind): Promise<Int> {
    try {
        if (kind == 0) { return await mid(i); }
        if (kind == 1) { return await start(i); }
        if (kind == 2) { return await new Svc().run(i); }
        return await Svc::twice(i);
    } catch (Exception e) {
        show("round " + i + ", kind " + kind, e);
        return new Int(-1);
    }
}

function async rounds(): Promise<Int> {
    int s = 0;
    for (int i = 0; i < 122; i++) {
        for (int kind = 0; kind < 4; kind++) { s = s + (await guarded(i, kind)).getValue(); }
    }
    return new Int(s);
}

print("rounds " + (await rounds()).getValue());

// From a loop of the script, compiled by now.
Promise<Int>[] started = new Promise<Int>[602];
for (int i = 0; i < 602; i++) { started[i] = i < 600 ? leaf(i % 119) : mid(i); }
int sum = 0;
for (int i = 0; i < 602; i++) {
    try { sum = sum + (await started[i]).getValue(); }
    catch (Exception e) { show("started " + i, e); }
}
print("sum " + sum);
