// An assignment body keeps the capture rule: a variable declared in a loop is
// captured with its value and may not change afterwards.
interface Change { function apply(int by): void; }
for (int i = 0; i < 2; i++) {
    int total = 0;
    Change change = by -> total += by;
    change.apply(1);
    print(total);
}
