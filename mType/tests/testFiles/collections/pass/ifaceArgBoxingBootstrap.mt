// MYT-614 (item 2): bootstrap for the callback test "MYT-614 Interface Call
// Arguments Are Boxed" (CollectionsTestSuite.cpp). Each via*() function passes
// an int literal to a method through an interface-typed receiver and returns
// the object that recorded the argument; the C++ side checks that the
// recorded value is a boxed Int. Output cannot show the difference: the
// runtime re-boxes a raw int wherever it is used.
// Declarations only: a callback bootstrap's top-level code does not run.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Sink<T> {
    function accept(T item): void;
}

// indexOf is also the name of a native function.
interface NamedSink<T> extends Sink<T> {
    function indexOf(T item): int;
}

// Not generic itself: T of Sink is bound by the `extends` clause.
interface IntSink extends Sink<Int> {
    function count(): int;
}

// Its own T is not Sink's T: Sink's T is bound to K here. An argument of
// accept() must be typed by K, whatever KeyedSink calls its other parameter.
interface KeyedSink<K, T> extends Sink<K> {
    function label(T text): void;
}

class KeyedRecorder<K, T> implements KeyedSink<K, T> {
    K last;

    constructor() {
    }

    public function accept(K item): void {
        this.last = item;
    }

    public function label(T text): void {
    }
}

class Recorder<T> implements NamedSink<T> {
    T last;
    int calls;

    constructor() {
        this.calls = 0;
    }

    public function accept(T item): void {
        this.last = item;
        this.calls = this.calls + 1;
    }

    public function indexOf(T item): int {
        this.last = item;
        return this.calls;
    }
}

class IntRecorder implements IntSink {
    Int last;
    int calls;

    constructor() {
        this.calls = 0;
    }

    public function accept(Int item): void {
        this.last = item;
        this.calls = this.calls + 1;
    }

    public function count(): int {
        return this.calls;
    }
}

// A top-level function named like the interface method. A call through an
// interface receiver resolves to the bare name `accept`; this function must
// not be taken for the callee.
function accept(int a, int b): int {
    return a + b;
}

// accept() is declared on Sink, the interface NamedSink extends.
function viaInheritedMethod(): Recorder<Int> {
    Recorder<Int> r = new Recorder<Int>();
    NamedSink<Int> sink = r;
    sink.accept(3);
    return r;
}

// indexOf() is declared on NamedSink itself, and shares its name with a native.
function viaOwnMethodNamedLikeNative(): Recorder<Int> {
    Recorder<Int> r = new Recorder<Int>();
    NamedSink<Int> sink = r;
    sink.indexOf(4);
    return r;
}

function viaNonGenericChildInterface(): IntRecorder {
    IntRecorder r = new IntRecorder();
    IntSink sink = r;
    sink.accept(5);
    return r;
}

// accept(T) of Sink, called through KeyedSink<Int, String>: the parameter is
// an Int (Sink's T is KeyedSink's K), not a String (KeyedSink's own T).
function viaParentParameterRenamedByChild(): KeyedRecorder<Int, String> {
    KeyedRecorder<Int, String> r = new KeyedRecorder<Int, String>();
    KeyedSink<Int, String> sink = r;
    sink.accept(7);
    return r;
}

// Control: a class-typed receiver always boxed.
function viaClassReceiver(): Recorder<Int> {
    Recorder<Int> r = new Recorder<Int>();
    r.accept(6);
    return r;
}

// MYT-620 (item 1): a subclass receiver calling a method it inherits. The
// call resolves to "IntOnlyRecorder::accept/T", which no class registers (the
// method belongs to Recorder), so the call had no signature: the int literal
// was stored unboxed and nothing was checked. Recorder's T is Int through the
// `extends` clause.
class IntOnlyRecorder extends Recorder<Int> {
    constructor() : super() {
    }
}

// The same through a generic subclass: Recorder's T is the receiver's E.
class ChildRecorder<E> extends Recorder<E> {
    constructor() : super() {
    }
}

// Two levels down.
class GrandChildRecorder extends ChildRecorder<Int> {
    constructor() : super() {
    }
}

function viaSubclassReceiver(): IntOnlyRecorder {
    IntOnlyRecorder r = new IntOnlyRecorder();
    r.accept(8);
    return r;
}

function viaGenericSubclassReceiver(): ChildRecorder<Int> {
    ChildRecorder<Int> r = new ChildRecorder<Int>();
    r.accept(9);
    return r;
}

function viaGrandChildReceiver(): GrandChildRecorder {
    GrandChildRecorder r = new GrandChildRecorder();
    r.accept(10);
    return r;
}
