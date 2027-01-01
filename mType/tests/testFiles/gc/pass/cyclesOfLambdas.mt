// Lambdas in reference cycles. The first part makes `count` of them each and
// drops them; the second keeps one lambda and drops what was made with it.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

interface Reader { function get(): int; }
interface Step { function of(int n): int; }

class Holder {
    public int n;
    public Reader? first = null;
    public Reader? second = null;
    public constructor(int n) { this.n = n; }

    public function readsItself(): void { this.first = () -> this.n; }
    // It keeps `this` without naming it.
    public function namesNothing(): void { this.first = () -> 1; }
    public function readTwice(): void {
        int k = this.n;
        this.first = () -> this.n + k;
        this.second = () -> this.n - k;
    }
}

// Dropped.

function readsItself(int i): int { Holder h = new Holder(i); h.readsItself(); return h.n; }
function namesNothing(int i): int { Holder h = new Holder(i); h.namesNothing(); return h.n; }
function readTwice(int i): int { Holder h = new Holder(i); h.readTwice(); return h.n; }

function readsALocal(int i): int {
    Holder h = new Holder(i);
    h.first = () -> h.n;
    return h.n;
}

// No object is part of this one.
function callsItself(int i): int {
    Step? sum = null;
    sum = (n) -> n <= 0 ? i : (sum == null ? 0 : sum.of(n - 1));
    return sum.of(2);
}

// The inner lambda reads a variable of the function, and one of the outer.
function nested(int i): int {
    Holder h = new Holder(i);
    h.first = () -> {
        int twice = i * 2;
        h.second = () -> h.n + twice - i * 2;
        return h.second == null ? 0 : h.second.get();
    };
    return h.first == null ? 0 : h.first.get();
}

function ofZero(Step? step): int { return step == null ? -1 : step.of(0); }

// Another lambda puts it into the variable, after the call has ended.
function assigner(int i): Reader {
    Step? held = null;
    return () -> {
        held = (n) -> held == null ? 0 : n + i;
        return ofZero(held);
    };
}
function assignedLater(int i): int { return assigner(i).get(); }

// The field loses a lambda that only keeps itself.
function replaced(int i): int {
    Holder h = new Holder(i);
    h.first = selfish(i);
    __native__gcLambda_collect();
    h.first = null;
    return h.n;
}
function selfish(int i): Reader {
    Reader? me = null;
    me = () -> me == null ? 0 : i;
    return me;
}

// The call ends, and the lambda with it: nothing is left for the collector.
function plain(int i): int {
    Reader r = () -> i;
    Reader same = r;
    return same.get();
}

function readsItselfs(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + readsItself(i); } return s; }
function namesNothings(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + namesNothing(i); } return s; }
function readTwices(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + readTwice(i); } return s; }
function readsALocals(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + readsALocal(i); } return s; }
function callsItselfs(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + callsItself(i); } return s; }
function nesteds(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + nested(i); } return s; }
function assignedLaters(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + assignedLater(i); } return s; }
function replaceds(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + replaced(i); } return s; }
function plains(int count): int { int s = 0; for (int i = 0; i < count; i++) { s = s + plain(i); } return s; }

// The call and its lambda wait for a promise nobody settles.
function async waits(int i, Promise<Int> never): Promise<Int> {
    Holder h = new Holder(i);
    h.first = () -> h.n + i;
    Int got = await never;
    return new Int(got.getValue() + (h.first == null ? 0 : h.first.get()));
}
function startWaits(int count): void {
    for (int i = 0; i < count; i++) { waits(i, __native__gcLambda_pending()); }
}

// In use. Every one gives the same number before a collection and after it.

class Kept {
    public static Reader? one = null;
    public static ArrayList<Reader> list = new ArrayList<Reader>();
    public static int sum = 0;
}

// The object goes with the other lambda of the call; this one reads it.
function keepFirstOfTwo(int i): void {
    Holder h = new Holder(i);
    Holder other = new Holder(i * 2);
    h.first = () -> h.n + other.n;
    h.second = () -> h.n - other.n;
    Kept::one = h.first;
    h.first = null;
}

// Two lambdas share the variables of the call; the object holds one of them.
function keepOneOfAFrame(int i): void {
    Holder h = new Holder(i);
    int k = i * 2;
    h.first = () -> h.n;
    Kept::one = () -> k + i;
}

function keepInList(int i): void {
    Holder h = new Holder(i);
    h.first = () -> h.n;
    h.second = () -> h.n * 2;
    Kept::list.add(h.second);
}

function keepNested(int i): void {
    Holder h = new Holder(i);
    Reader outer = () -> {
        int twice = i * 2;
        h.first = () -> h.n + twice;
        return twice;
    };
    outer.get();
    Kept::one = h.first;
    h.first = null;
}

// The object of every round goes with its lambda.
function keepBesideDropped(int i): void {
    int k = i * 2;
    Kept::one = () -> k + i;
    for (int j = 0; j < 5; j++) {
        Holder h = new Holder(j);
        h.first = () -> h.n;
    }
}

// A list that grows at its head.
class Link {
    public Link? next;
    public int n;
    public Reader? reader;
    public constructor(int n, Link? next) { this.n = n; this.next = next; this.reader = () -> this.n; }
}

function linkUp(int count): int {
    Link? head = null;
    for (int i = 0; i < count; i++) { head = new Link(i, head); }
    return head == null || head.reader == null ? -1 : head.reader.get();
}

function one(): int { return Kept::one == null ? -1 : Kept::one.get(); }
function listed(): int {
    int s = 0;
    for (Reader r : Kept::list) { s = s + r.get(); }
    return s;
}

// Two lambdas assign one variable, and read what the other one stored.
class Counter {
    public static Reader? up = null;
    public static Reader? down = null;
}
function makeCounter(int start): void {
    Int count = new Int(start);
    Counter::up = () -> { count = new Int(count.getValue() + 3); return count.getValue(); };
    Counter::down = () -> { count = new Int(count.getValue() - 1); return count.getValue(); };
}
function countOn(): int {
    return (Counter::up == null ? 0 : Counter::up.get()) * 100 + (Counter::down == null ? 0 : Counter::down.get());
}

// Nothing but the running call has the lambda.
function collectInside(int i): int {
    Holder h = new Holder(i);
    h.first = () -> {
        Holder mine = new Holder(i * 2);
        mine.first = () -> mine.n + h.n;
        h.first = null;
        __native__gcLambda_collect();
        return mine.first == null ? -1 : mine.first.get();
    };
    return h.first == null ? -1 : h.first.get();
}

// A native function has the lambda as an argument, and collects.
function giveToNative(int i): int {
    return __native__gcLambda_collectAndCall(selfish(i));
}

// The host gets the only reference to it.
function giveToHost(int i): Reader {
    Holder h = new Holder(i);
    h.first = () -> h.n + i;
    h.second = () -> h.n;
    return h.first == null ? () -> -1 : h.first;
}

// A lambda in a call that waits, and one that only a timer's call has.
function async addLater(Promise<Int> gate, int i): Promise<Int> {
    Holder h = new Holder(i);
    h.first = () -> h.n + i;
    Int got = await gate;
    Kept::sum = Kept::sum + got.getValue() + (h.first == null ? -1000 : h.first.get());
    return got;
}
function async timed(int i): Promise<Int> {
    Reader r = selfish(i);
    await delay(0);
    Kept::sum = Kept::sum + r.get();
    return new Int(0);
}
function addLaters(int count): void {
    Kept::sum = 0;
    for (int i = 0; i < count; i++) { addLater(__native__gcLambda_pending(), i); timed(i); }
}
function boxed(int n): Int { return new Int(n); }
function added(): int { return Kept::sum; }
