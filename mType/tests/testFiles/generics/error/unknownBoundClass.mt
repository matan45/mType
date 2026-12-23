// A misspelled bound was satisfied by every type argument.
interface Named { function name(): string; }
class Shelf<T extends Nmaed> { }
print("unreachable");
