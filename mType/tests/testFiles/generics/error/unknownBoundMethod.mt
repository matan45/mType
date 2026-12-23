// A misspelled bound was satisfied by every type argument.
interface Named { function name(): string; }
class Shelf { public function <T extends Nmaed> show(T x): void { } }
print("unreachable");
