// What never runs is checked like all other code.
function f(int k): int {
    switch (k) {
        case 1:
            return 1;
            int x = "a";
        default:
            return 2;
    }
}
print(f(1));
