// Globals the host reads and stores (ScriptAPI::setVariable). A variable is
// kept by name because a function uses it.
import * from "../lib/primitives/Int.mt";
import * from "../lib/collections/ArrayList.mt";

class VarPet {
    public string name;
    public constructor(string name) { this.name = name; }
}

class VarDog extends VarPet {
    public constructor() : super("dog") { }
}

int total = 1;
float rate = 0.5;
string title = "t";
Int boxed = new Int(1);
Int? maybeBoxed = null;
VarPet pet = new VarPet("cat");
VarPet? maybePet = null;
int[] numbers = [1, 2];
int[][] grid = new int[2][2];
Object any = new VarPet("any");
ArrayList<Int> list = new ArrayList<Int>();
final int LIMIT = 5;

public function newDog(): VarPet { return new VarDog(); }
public function newInts(): int[] { return [4, 5, 6]; }
public function newFloats(): float[] { return [0.5]; }
public function newGrid(): int[][] { return new int[3][1]; }
public function newList(): ArrayList<Int> { return new ArrayList<Int>(); }

public function sumTotal(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i++) { sum = sum + total; }
    return sum;
}

public function describe(): string {
    string text = $"{total} {rate / 2.0} {title} {boxed.getValue()} {pet.name} {numbers.length} {grid.length}";
    return text + $" {maybeBoxed == null} {maybePet == null} {any == null} {list.size()} {LIMIT}";
}
