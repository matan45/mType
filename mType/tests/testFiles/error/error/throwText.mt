// MYT-754: only exceptions can be thrown. This compiled, and no `catch` took it.
function fail(int n): int {
    if (n > 0) { return n; }
    throw "too small";
}

print(fail(1));
