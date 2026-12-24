// The body of a switch is a scope of its own, also with string labels.

function reuse(string k): int {
    switch (k) {
        case "a": int n = 5; break;
        case "b": n = 6; print("b " + n); break;
        default: string text = "default"; print(text);
    }
    int n = 7;
    string text = "after";
    print(text);
    return n;
}
print(reuse("a") + " " + reuse("b") + " " + reuse("c"));

function shadow(string k): int {
    int n = 1;
    switch (k) {
        case "a": int n = 2; print("inner " + n);
        case "b": n = 10; print("inner " + n);
    }
    return n;
}
print(shadow("a") + " " + shadow("b"));

function twice(string k): string {
    string result = "";
    switch (k) { case "x": string part = "one"; result += part; break; }
    switch (k) { case "x": string part = "two"; result += part; break; }
    return result;
}
print(twice("x"));

function nested(string outer, string inner): string {
    switch (outer) {
        case "o":
            int depth = 1;
            switch (inner) {
                case "i": int depth = 2; return "inner " + depth;
                default: string note = "none"; print(note);
            }
            string note = "outer";
            return note + " " + depth;
        default: return "-";
    }
}
print(nested("o", "i") + ", " + nested("o", "z") + ", " + nested("z", "z"));

interface Source { function get(): int; }
function lambdas(string[] keys): int {
    int sum = 0;
    for (string k : keys) {
        switch (k) {
            case "skip": int unused = 1; continue;
            case "stop": return sum;
            case "take": int taken = sum + 1; Source s = () -> taken * 10; sum += s.get(); break;
        }
        int taken = 1;
        sum += taken;
    }
    return sum;
}
print(lambdas(["take", "skip", "take", "other", "stop", "take"]));

// Too many labels for a table: the same scope rule.
function many(string k): int {
    switch (k) {
        case "k0": int n = 0; return n * 2;
        case "k1": n = 1; return n * 2;
        case "k2": n = 2; return n * 2;
        case "k3": n = 3; return n * 2;
        case "k4": n = 4; return n * 2;
        case "k5": n = 5; return n * 2;
        case "k6": n = 6; return n * 2;
        case "k7": n = 7; return n * 2;
        case "k8": n = 8; return n * 2;
        case "k9": n = 9; return n * 2;
        case "k10": n = 10; return n * 2;
        case "k11": n = 11; return n * 2;
        case "k12": n = 12; return n * 2;
        case "k13": n = 13; return n * 2;
        case "k14": n = 14; return n * 2;
        case "k15": n = 15; return n * 2;
        case "k16": n = 16; return n * 2;
        case "k17": n = 17; return n * 2;
        case "k18": n = 18; return n * 2;
        case "k19": n = 19; return n * 2;
        case "k20": n = 20; return n * 2;
        case "k21": n = 21; return n * 2;
        case "k22": n = 22; return n * 2;
        case "k23": n = 23; return n * 2;
        case "k24": n = 24; return n * 2;
        case "k25": n = 25; return n * 2;
        case "k26": n = 26; return n * 2;
        case "k27": n = 27; return n * 2;
        case "k28": n = 28; return n * 2;
        case "k29": n = 29; return n * 2;
        case "k30": n = 30; return n * 2;
        case "k31": n = 31; return n * 2;
        case "k32": n = 32; return n * 2;
        case "k33": n = 33; return n * 2;
        case "k34": n = 34; return n * 2;
        case "k35": n = 35; return n * 2;
        case "k36": n = 36; return n * 2;
        case "k37": n = 37; return n * 2;
        case "k38": n = 38; return n * 2;
        case "k39": n = 39; return n * 2;
        case "k40": n = 40; return n * 2;
        case "k41": n = 41; return n * 2;
        case "k42": n = 42; return n * 2;
        case "k43": n = 43; return n * 2;
        case "k44": n = 44; return n * 2;
        case "k45": n = 45; return n * 2;
        case "k46": n = 46; return n * 2;
        case "k47": n = 47; return n * 2;
        case "k48": n = 48; return n * 2;
        case "k49": n = 49; return n * 2;
        case "k50": n = 50; return n * 2;
        case "k51": n = 51; return n * 2;
        case "k52": n = 52; return n * 2;
        case "k53": n = 53; return n * 2;
        case "k54": n = 54; return n * 2;
        case "k55": n = 55; return n * 2;
        case "k56": n = 56; return n * 2;
        case "k57": n = 57; return n * 2;
        case "k58": n = 58; return n * 2;
        case "k59": n = 59; return n * 2;
        case "k60": n = 60; return n * 2;
        case "k61": n = 61; return n * 2;
        case "k62": n = 62; return n * 2;
        case "k63": n = 63; return n * 2;
        case "k64": n = 64; return n * 2;
        case "k65": n = 65; return n * 2;
        case "k66": n = 66; return n * 2;
        case "k67": n = 67; return n * 2;
        case "k68": n = 68; return n * 2;
        case "k69": n = 69; return n * 2;
        case "k70": n = 70; return n * 2;
        case "k71": n = 71; return n * 2;
        case "k72": n = 72; return n * 2;
        case "k73": n = 73; return n * 2;
        case "k74": n = 74; return n * 2;
        case "k75": n = 75; return n * 2;
        case "k76": n = 76; return n * 2;
        case "k77": n = 77; return n * 2;
        case "k78": n = 78; return n * 2;
        case "k79": n = 79; return n * 2;
        case "k80": n = 80; return n * 2;
        case "k81": n = 81; return n * 2;
        case "k82": n = 82; return n * 2;
        case "k83": n = 83; return n * 2;
        case "k84": n = 84; return n * 2;
        case "k85": n = 85; return n * 2;
        case "k86": n = 86; return n * 2;
        case "k87": n = 87; return n * 2;
        case "k88": n = 88; return n * 2;
        case "k89": n = 89; return n * 2;
        case "k90": n = 90; return n * 2;
        case "k91": n = 91; return n * 2;
        case "k92": n = 92; return n * 2;
        case "k93": n = 93; return n * 2;
        case "k94": n = 94; return n * 2;
        case "k95": n = 95; return n * 2;
        case "k96": n = 96; return n * 2;
        case "k97": n = 97; return n * 2;
        case "k98": n = 98; return n * 2;
        case "k99": n = 99; return n * 2;
        case "k100": n = 100; return n * 2;
        case "k101": n = 101; return n * 2;
        case "k102": n = 102; return n * 2;
        case "k103": n = 103; return n * 2;
        case "k104": n = 104; return n * 2;
        case "k105": n = 105; return n * 2;
        case "k106": n = 106; return n * 2;
        case "k107": n = 107; return n * 2;
        case "k108": n = 108; return n * 2;
        case "k109": n = 109; return n * 2;
        case "k110": n = 110; return n * 2;
        case "k111": n = 111; return n * 2;
        case "k112": n = 112; return n * 2;
        case "k113": n = 113; return n * 2;
        case "k114": n = 114; return n * 2;
        case "k115": n = 115; return n * 2;
        case "k116": n = 116; return n * 2;
        case "k117": n = 117; return n * 2;
        case "k118": n = 118; return n * 2;
        case "k119": n = 119; return n * 2;
        case "k120": n = 120; return n * 2;
        case "k121": n = 121; return n * 2;
        case "k122": n = 122; return n * 2;
        case "k123": n = 123; return n * 2;
        case "k124": n = 124; return n * 2;
        case "k125": n = 125; return n * 2;
        case "k126": n = 126; return n * 2;
        case "k127": n = 127; return n * 2;
        case "k128": n = 128; return n * 2;
        case "k129": n = 129; return n * 2;
        default: n = -1; return n;
    }
}
int n = many("k129") + many("k0") + many("?");
print(n);

switch ("top") {
    case "top": int inTop = 3; print(inTop);
}
int inTop = 4;
print(inTop);

function hot(string[] keys): int {
    int total = 0;
    for (int i = 0; i < 20000; i++) {
        switch (keys[i % 3]) {
            case "a": int step = 1; total += step; break;
            case "b": int other = 2; total += other; break;
        }
        int step = 3;
        total += step;
    }
    return total;
}
print(hot(["a", "b", "c"]));
