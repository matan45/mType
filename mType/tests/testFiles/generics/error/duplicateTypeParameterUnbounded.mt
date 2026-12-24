// MYT-740: the second T has no bound to add.
interface Named { function name(): string; }
function <T extends Named, T> both(T a, T b): void { }
print("unreachable");
