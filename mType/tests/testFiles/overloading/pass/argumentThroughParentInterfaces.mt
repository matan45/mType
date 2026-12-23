// An argument fits a parameter that is any of its supertypes: the interface of
// a parent class, the parent of an interface, a generic supertype. The nearest
// one wins, and Object is always the last choice.
import * from "../../lib/primitives/Int.mt";

interface Root { }
interface Leaf extends Root { }
interface Source<T> { }

class Base { constructor() { } }
class Mid extends Base implements Leaf { constructor() : super() { } }
class Low extends Mid { constructor() : super() { } }
class Again extends Mid implements Leaf { constructor() : super() { } }
class Crate<T> implements Leaf, Source<T> { constructor() { } }
class IntCrate extends Crate<Int> { constructor() : super() { } }

function root(Root? p): string { return "Root"; }
function root(int p): string { return "int"; }

function leaf(Leaf p): string { return "Leaf"; }
function leaf(Root p): string { return "Root"; }

function any(Object p): string { return "Object"; }
function any(Root p): string { return "Root"; }

function object(Object p): string { return "Object"; }
function object(int p): string { return "int"; }

function source(Source<Int> p): string { return "Source"; }
function source(int p): string { return "int"; }

function crate(Crate<Int> p): string { return "Crate"; }
function crate(int p): string { return "int"; }

function again(Mid p): string { return "Mid"; }
function again(Leaf p): string { return "Leaf"; }

class Target {
    public string made;

    constructor(Root p) { this.made = "Root"; }
    constructor(int p) { this.made = "int"; }

    public function take(Root p): string { return "Root"; }
    public function take(int p): string { return "int"; }

    public static function pick(Root p): string { return "Root"; }
    public static function pick(int p): string { return "int"; }

    public function rank(Leaf p): int { return 4; }
}
class SubTarget extends Target implements Leaf {
    constructor() : super(1) { }
}

function main(): void {
    Leaf asLeaf = new Low();
    Low? maybe = new Low();
    print(root(new Mid()));
    print(root(new Low()));
    print(root(asLeaf));
    print(root(maybe));
    print(root(new Crate<Int>()));
    print(root(7));
    print(leaf(new Low()));
    print(leaf(asLeaf));
    print(any(new Low()));
    print(object(asLeaf));
    print(object(new Crate<Int>()));
    print(source(new Crate<Int>()));
    print(source(new IntCrate()));
    print(crate(new IntCrate()));
    print(again(new Again()));

    Target t = new Target(new Low());
    print(t.made);
    print(t.take(new Low()));
    print(Target::pick(new Low()));

    // The type of the call is known, so the comparison is a numeric one.
    SubTarget s = new SubTarget();
    print(2.5 < s.rank(s));
}
main();
