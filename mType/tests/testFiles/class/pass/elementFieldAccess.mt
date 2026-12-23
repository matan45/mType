// Private and protected fields of an array element, where they are accessible:
// in the class itself, and for a protected field in a subclass. Hot enough for
// both the inline caches and compiled code.
class Cell {
    private int secret;
    protected int shared;
    private static int made = 0;
    public constructor(int v) { this.secret = v; this.shared = v; Cell::made = Cell::made + 1; }
    public function bump(Cell[] cells): int {
        cells[0].secret = cells[0].secret + 1;
        return cells[0].secret;
    }
    public static function total(): int { return Cell::made; }
}

class SubCell extends Cell {
    public constructor(int v): super(v) { }
    public function raise(Cell[] cells): int {
        cells[0].shared = cells[0].shared + 2;
        return cells[0].shared;
    }
}

value class Coin {
    private int side;
    public constructor(int side) { this.side = side; }
    public function flip(Coin[] coins): int {
        coins[0].side = coins[0].side + 1;
        return coins[0].side;
    }
}

Cell[] cells = [new Cell(0), new SubCell(0)];
SubCell sub = new SubCell(0);
Coin coin = new Coin(0);
Coin[] coins = [coin];
int a = 0;
int b = 0;
int c = 0;
for (int i = 0; i < 5000; i++) {
    a = cells[0].bump(cells);
    b = sub.raise(cells);
    c = coin.flip(coins);
}
print(a + " " + b + " " + c);
print(coin.flip([coin]));
print(Cell::total());
