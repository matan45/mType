// MYT-649: an Int box is not an argument for a string parameter.
import * from "../../lib/primitives/Int.mt";

class Printer {
    public constructor() {}
    public function show(string s): void { print(s); }
}

Int b = 4;
Printer p = new Printer();
p.show(b);

// Expected error: Method 'show' parameter 1 expects string but got object
