// A function of the script called blockOn is the one that the script calls;
// the library goes on using the built-in one.

import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/net/Http.mt";

function blockOn(int value): int {
    return value * 2;
}

print(blockOn(4));
try {
    Http::get("http://127.0.0.1:1/x");
    print("connected");
} catch (Exception e) {
    print(e.getClass().getSimpleName());
}
