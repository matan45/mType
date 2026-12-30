// MYT-729: `Unit u = arr[i]` in a hot loop (it had an opcode of its own), and
// the opcodes after the removed ones, through a .mtc round trip.
import * from "../../lib/exceptions/Exception.mt";

class Unit {
    public int hp;
    public bool selected;
    public constructor(int hp, bool selected) { this.hp = hp; this.selected = selected; }
}

function total(Unit[] units, int rounds): int {
    int sum = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        for (int i = 0; i < units.length; i = i + 1) {
            Unit u = units[i];
            if (u.selected) {
                u.hp = u.hp + 1;
                sum = sum + u.hp;
            }
        }
    }
    return sum;
}

Unit[] units = new Unit[20];
for (int i = 0; i < units.length; i = i + 1) {
    units[i] = new Unit(i, i % 2 == 0);
}
print(total(units, 500));
print(units[0].hp + " " + units[1].hp);

Unit[][] grid = new Unit[2][3];
grid[1][2] = units[4];
Unit g = grid[1][2];
g.hp = 7;
print(units[4].hp);

int[][] numbers = new int[3][4];
numbers[2][1] = 9;
int n = numbers[2][1];
print(n);

interface Step { function apply(int x): int; }
int factor = 3;
Step step = x -> x * factor;
print(step.apply(step.apply(2)));
try {
    Unit past = units[20];
    print("no error " + past.hp);
} catch (Exception e) {
    print("caught");
}
