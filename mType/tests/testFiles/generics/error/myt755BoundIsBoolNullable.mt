// MYT-755: a `T?` of `T extends Bool` may be null, which is no condition.
import * from "../../lib/primitives/Bool.mt";
function <T extends Bool> describe(T? flag): string { return flag ? "yes" : "no"; }
print(describe(new Bool(true)));
