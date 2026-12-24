// MYT-743: an error an operator raises names the instruction.
function compare(string a, string b): bool {
    return a >= b;
}

print(compare("a", "b"));
