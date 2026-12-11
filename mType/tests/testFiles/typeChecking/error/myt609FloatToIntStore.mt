// MYT-609: float -> int is narrowing, so it is never implicit: storing 2.5
// into an int local is rejected (it used to keep the float in the int).
function f(): int {
    int x = 1;
    x = 2.5;
    return x;
}

print(f());
