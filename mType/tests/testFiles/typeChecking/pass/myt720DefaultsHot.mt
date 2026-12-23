// MYT-720: the defaults once the function and the loop are compiled.
function hot(int times): int {
    int sum;
    for (int i = 0; i < times; i++) {
        int step;
        step = step + 2;
        sum = sum + step;
    }
    return sum;
}

print(hot(20000));
int all;
for (int i = 0; i < 3000; i++) {
    all += hot(3);
}
print(all);
