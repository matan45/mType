// MYT-609: `x += 0.5` on an int is `x = x + 0.5`, a float stored into an
// int, and is rejected as in C# (Java's implicit narrowing cast is not
// followed). It used to store 1.5 into the int.
function f(): int {
    int x = 1;
    x += 0.5;
    return x;
}

print(f());
