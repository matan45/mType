// MYT-735: a lambda gives no null where the method returns a non-null type.
import * from "../../lib/functional/Function.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
Function<Int, String> f = i -> null;
print(f.apply(1) == null);
