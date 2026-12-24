function kind(string s): int {
    switch (s) {
        case "a": return 1;
        case "b": return 2;
        case "a": return 3;
        default: return 0;
    }
}
print(kind("a"));
