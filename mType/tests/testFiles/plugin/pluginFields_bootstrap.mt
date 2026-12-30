// MYT-658: classes for the objGet / objSet / ScriptAPI field tests of
// PluginTestSuite. Loaded with parseAndRegisterClasses, so top-level code is
// not executed. The __native__pt_* names are natives the tests register.
import * from "../lib/primitives/Int.mt";
import * from "../lib/primitives/String.mt";
import * from "../lib/exceptions/IllegalArgumentException.mt";

interface FieldNamed {
    function title(): string;
}

class FieldPet implements FieldNamed {
    public string name;
    public constructor(string name) { this.name = name; }
    public function title(): string { return this.name; }
}

class FieldDog extends FieldPet {
    public constructor(string name) : super(name) {}
}

class FieldBox<T> {
    public T content;
    public constructor(T content) { this.content = content; }
}

class FieldBase {
    public string inherited = "base";
    public string tag = "base tag";
    public function baseTag(): string { return this.tag; }
}

class FieldHolder extends FieldBase {
    public static int total = 0;
    public static float rate = 0.5;
    public static Int boxedTotal = new Int(0);
    public static FieldPet mascot = new FieldPet("owl");
    public static FieldPet? maybeMascot = null;
    public static final int LIMIT = 5;
    public final int id;
    public int count = 1;
    public float ratio = 0.5;
    public Int boxed = new Int(1);
    public FieldPet pet = new FieldPet("cat");
    public FieldPet? maybe = null;
    public FieldNamed named = new FieldPet("bird");
    public int[] numbers = [1, 2];
    public string tag = "own tag";
    private int hidden = 3;
    public constructor(int id) { this.id = id; }
    public function peek(): int { return this.hidden; }
}

function newHolder(int id): FieldHolder { return new FieldHolder(id); }
function newDog(): FieldDog { return new FieldDog("rex"); }
function newIntBox(): FieldBox<Int> { return new FieldBox<Int>(new Int(1)); }
function baseTagOf(FieldHolder h): string { return h.baseTag(); }
function sumTotal(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) { sum = sum + FieldHolder::total; }
    return sum;
}
function hiddenOf(FieldHolder h): int { return h.peek(); }

// The script catches what a script-side Field.set would raise.
function storeCaught(FieldHolder h): string {
    try {
        __native__pt_store(h);
    } catch (IllegalArgumentException e) {
        return "caught: " + e.getMessage();
    }
    return "not caught";
}
