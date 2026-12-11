// MYT-629: bootstrap of "MYT-629 lambda names do not depend on earlier
// compiles" (LibraryTestSuite_ProcessState.cpp). Declarations only. Two
// interpreters compile it; its lambdas must get the same names both times.
interface IntOp {
    function apply(int x): int;
}

function twice(): int {
    IntOp doubled = x -> x * 2;
    IntOp next = x -> x + 1;
    return doubled.apply(next.apply(3));
}
