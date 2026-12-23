// A misspelled bound was satisfied by every type argument.
interface Named { function name(): string; }
class Box<T> { }
class Shelf<T extends Box<Nmaed>> { }
print("unreachable");
