// Labels are duplicates only when their values are known to be equal. Of two
// labels that happen to be equal at run time the first one matches.

import { String } from "../../lib/primitives/String.mt";

class Level {
    public static final int LOW = 1;
    public static final int FIRST = 1;
    public static int next = 1;
}

function name(int x): string {
    final int one = 1;
    switch (x) {
        case Level::LOW: return "low";
        case Level::FIRST: return "first";
        case one: return "one";
        case 1: return "literal";
        case Level::next + 1: return "next";
        case 2: return "two";
        default: return "other";
    }
}
print(name(1) + " " + name(2) + " " + name(3));

int calls = 0;
function label(): int { calls++; return calls; }
match (2) {
    case label() -> print("one");
    case label() -> print("two " + calls);
    default -> print("none");
}

// The same labels in a nested switch, and in the next one, are others.
switch (1) {
    case 1:
        switch (2) {
            case 1: print("inner one"); break;
            case 2: print("inner two"); break;
            default: print("inner default");
        }
        match (1) { case 1 -> print("inner match"); default -> print("inner default"); }
        break;
    case 2: print("two"); break;
    default: print("default");
}
switch (-1) {
    case 1: print("one"); break;
    case -1: print("minus one"); break;
    case 0: print("zero"); break;
}
switch (0.5) {
    case 0: print("zero"); break;
    case 0.5: print("half"); break;
    case 1: print("one"); break;
}
switch (9007199254740993) {
    case 9007199254740992: print("even"); break;
    case 9007199254740993: print("odd"); break;
}
switch (true) {
    case false: print("no"); break;
    case true: print("yes"); break;
}
String? s = new String("");
switch (s) {
    case null: print("null"); break;
    case "": print("empty"); break;
    case "null": print("text"); break;
}
