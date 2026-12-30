// MYT-726: a subclass that does not repeat the annotation does not inherit a
// generated equals / hashCode that ignores its own fields.
@EqualsAndHashCode
class Person {
    public string name;
    public constructor(string name) { this.name = name; }
}

class Player extends Person {
    public int[] scores;
    public constructor(string name, int[] scores): super(name) { this.scores = scores; }
}

int[] mine = [1];
int[] other = [1];
Player p = new Player("Ann", mine);
print("same: " + p.equals(new Player("Ann", mine)) + " " + (p.hashCode() == new Player("Ann", mine).hashCode()));
print("other scores: " + p.equals(new Player("Ann", other)));
print("other name: " + p.equals(new Player("Bob", mine)));
