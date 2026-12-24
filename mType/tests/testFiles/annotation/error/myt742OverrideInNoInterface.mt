// MYT-742: no interface on the way up has a `next` with two parameters.
interface Source { function next(int last): int; }
interface Middle extends Source { }
class Counter implements Middle {
    @Override public function next(int last): int { return last + 1; }
    @Override public function next(int last, int skip): int { return last + skip; }
}
print(new Counter().next(1));
