// What never runs is checked like all other code.
function f(int k): int {
    match (k) {
        case 1 -> { return 1; }
        default -> {
            return 2;
            int x = "a";
        }
    }
}
print(f(1));
