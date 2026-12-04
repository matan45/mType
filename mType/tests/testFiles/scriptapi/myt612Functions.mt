// MYT-612: functions called from C++ by ScriptApiNativeTestSuite.
//  - twice: called after runScript has returned (the compiled program used
//    to be released when the script ended).
//  - same / differ: `==` and `!=` on Object parameters, called with a raw
//    bool and a raw int. Typed source cannot build that pair; C++ can.
function twice(int x): int {
    return x * 2;
}

function same(Object a, Object b): bool {
    return a == b;
}

function differ(Object a, Object b): bool {
    return a != b;
}
