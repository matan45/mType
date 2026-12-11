// MYT-609: a type-inferred local captured by a lambda keeps its int type in
// the lambda, so comparing it with the lambda's float parameter widens it
// (it was untyped, and the comparison failed at run time).
interface Check {
    function test(float limit): bool;
}

function make(): Check {
    base = 2;
    Check c = limit -> base > limit;
    return c;
}

Check check = make();
print(check.test(1.5));
print(check.test(2.5));

// Expected output:
// true
// false
