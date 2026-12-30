// MYT-755: a value of `T extends Bool` is a Bool where a condition is needed. It
// was "cannot be used as a condition".
import * from "../../lib/primitives/Bool.mt";

function <T extends Bool> describe(T flag): string {
    string text = flag ? "yes" : "no";
    if (flag) { text += " if"; }
    if (!flag) { text += " not"; }
    if (flag && true) { text += " and"; }
    if (flag || false) { text += " or"; }
    int rounds = 0;
    while (flag && rounds < 2) { rounds++; }
    do { rounds += 10; } while (!flag && rounds < 30);
    return text + " " + rounds;
}
class Switch<B extends Bool> {
    private B on;
    public constructor(B on) { this.on = on; }
    public function read(): string { return this.on ? "on" : "off"; }
}

print(describe(new Bool(true)));
print(describe(new Bool(false)));
print(describe(true));
print(new Switch<Bool>(new Bool(false)).read() + " " + new Switch<Bool>(true).read());
int yes = 0;
for (int i = 0; i < 3000; i++) { if (describe(i % 2 == 0) == "yes if and or 12") { yes++; } }
print(yes);
