// The last case runs out of the switch without a return.
function name(int n): string {
    switch (n) {
        case 1: return "one";
        default: print("other");
    }
}
print(name(1));
