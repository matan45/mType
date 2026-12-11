// MYT-612: a toString() that throws, called by string concatenation, throws
// into the script's try/catch, in interpreted and compiled code.
import * from "../../lib/exceptions/Exception.mt";

class Bad {
    public constructor() {}
    public function toString(): string { throw new Exception("no text"); }
}

function attempt(int i): string {
    try {
        return "x" + new Bad() + i;
    } catch (Exception e) {
        return "caught " + e.getMessage();
    }
}

print(attempt(0));
string last = "";
for (int i = 0; i < 300; i = i + 1) {
    last = attempt(i);
}
print(last);

// Expected output:
// caught no text
// caught no text
