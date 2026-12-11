// MYT-612: `break` in a lambda body binds to loops of that body only. In a
// lambda written inside a loop it compiled and jumped out of the enclosing
// loop when the lambda was created.
interface R { function run(): int; }

for (int i = 0; i < 3; i = i + 1) {
    int k = i;
    R r = () -> {
        if (k >= 0) { break; }
        return 1;
    };
    print("iteration " + i + " " + r.run());
}
