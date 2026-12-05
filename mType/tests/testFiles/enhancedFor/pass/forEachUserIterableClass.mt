// MYT-614 (item 1): for-each over a user class that implements Iterable<X>
// without being generic itself. The element type is the X of Iterable<X>; it
// used to be the first type argument of the source's own type, so a
// non-generic source iterated as Object and `for (Player p : roster)` was
// rejected. An Object loop variable is accepted as before.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";

class Player {
    private string name;

    public constructor(string name) {
        this.name = name;
    }

    public function getName(): string {
        return this.name;
    }
}

class Roster implements Iterable<Player> {
    private ArrayList<Player> players;

    public constructor() {
        this.players = new ArrayList<Player>();
    }

    public function sign(Player p): void {
        this.players.add(p);
    }

    public function iterator(): Iterator<Player> {
        return this.players.iterator();
    }

    public function toArray(): Player[] {
        return this.players.toArray();
    }
}

function main(): void {
    Roster roster = new Roster();
    roster.sign(new Player("ann"));
    roster.sign(new Player("bob"));

    string names = "";
    for (Player p : roster) {
        names = names + p.getName() + ";";
    }
    print("typed loop variable: " + names);

    int count = 0;
    for (Object o : roster) {
        count = count + 1;
    }
    print("Object loop variable: " + count);
}
main();

// Expected output:
// typed loop variable: ann;bob;
// Object loop variable: 2
