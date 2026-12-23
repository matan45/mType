// MYT-719: from a .mtc, @Override was checked before the program's own
// interfaces were registered, so the program did not start.
interface Sized {
    function size(): int;
}

class Pair implements Sized {
    public constructor() { }

    @Override
    public function size(): int {
        return 2;
    }
}

Sized s = new Pair();
print(s.size());
