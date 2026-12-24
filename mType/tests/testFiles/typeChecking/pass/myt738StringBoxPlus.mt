// MYT-738: `+` with a String object on either side is a string, whatever the
// other operand is. `text + 1.5` was typed as float and `text + 1` as nothing,
// so the first could not be stored in a string and both fitted an int.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Tag {
    public String name = new String("tag");
    public string plain = "plain";
    public constructor() {}
    @Override
    public function toString(): string { return "Tag"; }
}

function text(): String { return new String("t"); }
function half(): Float { return new Float(0.5); }

function primitives(String s, int i, float f, bool b): string {
    string right = s + i;
    right = right + "," + (s + f) + "," + (s + b);
    string left = i + s;
    left = left + "," + (f + s) + "," + (b + s);
    string literals = s + 1;
    literals = literals + "," + (1.5 + s) + "," + (s + true) + "," + (s + "x") + "," + ("x" + s);
    return right + " " + left + " " + literals;
}

function boxes(String s, Int i, Float f, Bool b): string {
    string right = s + i;
    right = right + "," + (s + f) + "," + (s + b) + "," + (s + s);
    string left = i + s;
    left = left + "," + (f + s) + "," + (b + s) + "," + (text() + half()) + "," + (half() + text());
    // A Bool object has no sum either: these are texts too.
    string flags = b + i;
    flags = flags + "," + (b + 1.5) + "," + (1 + b) + "," + (i + true);
    return right + " " + left + " " + flags;
}

function compound(String s): string {
    string plain = "p";
    plain += s;
    plain += 1.5;
    String boxed = s;
    boxed += 1.5;
    boxed += 2;
    boxed += true;
    Tag tag = new Tag();
    tag.name += 0.5;
    tag.name += tag;
    tag.plain += s;
    return plain + " " + boxed + " " + tag.name + " " + tag.plain;
}

function boxedResult(String s, float f): String { return s + f; }

// The overload of the text runs, not the one of the number.
function kind(float x): string { return "float " + x; }
function kind(string x): string { return "string " + x; }

function contexts(String s, Int i): string {
    string[] all = [s + 1, 2.5 + s, s + i];
    String? maybe = new String("some");
    string some = maybe == null ? "none" : maybe + 0.5;
    string chosen = i > 0 ? s + 1.5 : "none";
    string picked = "";
    switch (s + i) {
        case "s1": picked = "one"; break;
        case "s2": picked = "two"; break;
        default: picked = "other";
    }
    string chain = s + 1 + 2.5 + i;
    string sums = 1 + 2 + s + 3;
    return all[0] + all[1] + all[2] + " " + some + " " + chosen + " " + picked + " " + chain + " " + sums +
           " " + (s + 1.5 == "s1.5") + " " + (s + 1).length() + " " + kind(s + 1.5);
}

for (int round = 0; round < 3; round++) {
    String s = new String("s");
    print(primitives(s, 1 + round, 1.5, round == 1));
    print(boxes(s, new Int(1 + round), new Float(1.5), new Bool(round == 1)));
    print(compound(s));
    print(boxedResult(s, 2.5).toUpperCase() + " " + contexts(s, new Int(1 + round)));
}

// Numbers are still added.
Int two = new Int(2);
float sum = two + 1.5;
int whole = two + two;
print(sum + " " + whole + " " + (new Float(0.5) + 1));
