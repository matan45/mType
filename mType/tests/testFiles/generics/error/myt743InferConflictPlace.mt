// MYT-743: the error names the call whose arguments disagree on T.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function <T> same(T a, T b): T { return a; }

Int r = same(new Int(1), new String("a"));
