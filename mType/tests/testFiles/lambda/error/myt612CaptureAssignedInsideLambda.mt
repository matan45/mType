// MYT-612: a lambda may not assign a loop variable it captures: each lambda
// has its own copy, taken when it was created.
interface Reader { function read(): int; }

function go(): int {
    Reader[] rs = new Reader[3];
    for (int i = 0; i < 3; i = i + 1) {
        int v = i;
        rs[i] = () -> {
            v = v + 1;
            return v;
        };
    }
    return rs[0].read();
}

print(go());
