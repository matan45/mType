// A T may be anything, so it is no condition.
function <T> pick(T value): string {
    if (value) { return "picked"; }
    return "not picked";
}

print(pick(1));
