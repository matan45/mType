// MYT-602 (1): an array argument to a free function accepted any array
// (validateFunctionParameters skipped array-to-array). It now follows the
// assignment rule: element types must match exactly (MYT-137).

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

function takeNums(Num[] a): int {
    return a.length;
}

Tag[] t = new Tag[2];
print(takeNums(t));
