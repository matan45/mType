// MYT-740: a repeated type parameter without a second bound is a mistake.
class Pair<T, T> { }
print("unreachable");
