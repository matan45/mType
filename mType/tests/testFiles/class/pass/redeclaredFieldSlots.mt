// A field a subclass redeclares is a second field. The code of each class, and
// a receiver of each static type, reads and writes that class's own: writes
// used to go to the subclass's field while reads came from the parent's.
import * from "../../lib/primitives/Int.mt";

class Base {
    public int n;
    private string mark;
    public Base? link;

    public constructor(int n) {
        this.n = n;
        this.mark = "base";
        this.link = null;
    }
    public function get(): int { return this.n; }
    public function getBare(): int { return n; }
    public function set(int v): void { this.n = v; }
    public function setBare(int v): void { n = v; }
    public function add(int v): void { this.n += v; n -= 1; }
    public function steps(): string { return this.n++ + " " + (++this.n) + " " + n-- + " " + (--n); }
    public function getMark(): string { return this.mark; }
    public function setMark(string v): void { this.mark = v; }
    public function byLambda(): int {
        Supplier s = () -> { this.n = this.n + 5; return this.n; };
        return s.get();
    }
}

interface Supplier { function get(): int; }

class Child extends Base {
    public int n;
    private string mark;

    public constructor(int parents, int mine): super(parents) {
        this.n = mine;
        this.mark = "child";
    }
    public function mine(): int { return this.n; }
    public function setMine(int v): void { this.n = v; }
    public function parents(): int { return super.n; }
    public function childMark(): string { return this.mark; }
}

class Leaf extends Child {
    public constructor(): super(7, 8) { }
    public function bump(): int { n = n + 1; this.n += 1; return n; }
}

function show(string what, Child c): void {
    print(what + ": " + c.parents() + " " + c.get() + " " + c.getBare() + " / " + c.mine() + " " + c.n);
}

Child c = new Child(3, 4);
show("constructors", c);
c.set(10);
show("set", c);
c.setBare(11);
show("bare set", c);
c.add(5);
show("compound", c);
print("steps " + c.steps());
show("after steps", c);
print("lambda " + c.byLambda());
show("after lambda", c);
c.setMine(40);
show("child's set", c);

print("private: " + c.getMark() + " " + c.childMark());
c.setMark("changed");
print("private: " + c.getMark() + " " + c.childMark());

Base b = c;
b.n = 100;
b.n += 1;
b.n++;
show("through Base", c);
print(b.n + " " + ((Base) c).n + " " + c.n);
c.n = 41;
show("through Child", c);

Base holder = new Base(0);
holder.link = c;
if (holder.link != null) {
    holder.link.n = 200;
    print("member chain: " + holder.link.n);
}
show("after member chain", c);

Base[] all = [c, holder];
all[0].n = 300;
print("element: " + all[0].n);
Child[] children = [c];
children[0].n = 42;
print("element: " + children[0].n);
show("after elements", c);

function pick(Base x): Base { return x; }
pick(c).n = 400;
print("call result: " + pick(c).n);
show("after call result", c);

Leaf leaf = new Leaf();
print("leaf " + leaf.bump() + " " + leaf.parents() + " " + leaf.get());
