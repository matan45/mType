// MYT-612: `continue` in a lambda body binds to loops of that body only.
interface R { function run(): int; }

for (int i = 0; i < 3; i = i + 1) {
    int k = i;
    R r = () -> {
        if (k >= 0) { continue; }
        return 1;
    };
    print("iteration " + i + " " + r.run());
}
