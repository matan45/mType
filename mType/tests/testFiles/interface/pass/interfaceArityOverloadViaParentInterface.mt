// MYT-581 AC2: a child interface adds an overload of a parent interface's
// method. Through the child-interface receiver both arities resolve; through
// the parent receiver the parent's arity does.

interface Reader {
    function read(): int;
}

interface RangeReader extends Reader {
    function read(int offset): int;
}

class Tape implements RangeReader {
    private int[] cells;
    public constructor() { this.cells = [10, 20, 30]; }
    public function read(int offset): int { return this.cells[offset]; }
    public function read(): int { return this.cells[0]; }
}

RangeReader r = new Tape();
print(r.read());
print(r.read(2));
Reader base = r;
print(base.read());

// Expected output:
// 10
// 30
// 10
