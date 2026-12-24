// MYT-740: the circle runs through the second bound of T.
interface Named { function name(): string; }
class Loop<T extends Named, T extends U, U extends T> { }
print("unreachable");
