// A misspelled bound was satisfied by every type argument.
interface Named { function name(): string; }
function <T extends Nmaed> show(T x): void { }
print("unreachable");
