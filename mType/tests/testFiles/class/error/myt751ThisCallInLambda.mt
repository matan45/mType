// MYT-751: a lambda may run at any time, or never.
class Base { public constructor() { print("Base()"); } }
interface Run { function run(): void; }
class Kid extends Base {
    public constructor(bool b) { Run r = () -> this(5); r.run(); }
    public constructor(int n) { print("n" + n); }
}
new Kid(true);
