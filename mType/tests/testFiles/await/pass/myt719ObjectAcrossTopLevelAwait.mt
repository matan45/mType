// MYT-719: an object of the script's own frame is still there after a top-level
// await. The frame was popped when the script suspended, which freed the
// objects its saved copy used on resuming.
class Cell {
    public int x;
    public constructor(int x) { this.x = x; }
}

Cell first = new Cell(5);
int seen = first.x;
await delay(3);
Cell second = new Cell(9);
print(first.x + " " + second.x + " " + seen);
await delay(3);
Cell third = new Cell(12);
print(first.x + " " + second.x + " " + third.x);
