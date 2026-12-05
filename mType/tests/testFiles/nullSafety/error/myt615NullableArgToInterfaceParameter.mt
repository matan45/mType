// MYT-615: a nullable argument for an interface-method parameter declared
// without `?` is a compile error, as for a class method or a function. An
// interface signature did not record a parameter's `?`, so every parameter
// counted as nullable and the null surfaced inside the implementation as
// "CALL_METHOD requires an object instance or lambda".

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Predicate.mt";

interface Checker {
    function check(Predicate<Int> rule, Int x): bool;
}

class Runner implements Checker {
    public function check(Predicate<Int> rule, Int x): bool { return rule.test(x); }
}

Checker checker = new Runner();
Predicate<Int>? rule = null;
print(checker.check(rule, new Int(1)));

// Expected error: Cannot pass nullable value to non-nullable parameter 1 of 'check'
