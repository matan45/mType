// MYT-553: Field.get(null) and Field.set(null, v) read and write a static
// field of any type. Compiled code sees the reflective write: read
// directly, from a static method by bare name, and in a hot loop.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface IntOp {
    function apply(int x): int;
}

class Label {
    public string text;

    public constructor(string text) {
        this.text = text;
    }
}

class Config {
    public static int count = 1;
    public static float ratio = 0.5;
    public static bool enabled = false;
    public static string name = "none";
    public static Int boxed = new Int(2);
    public static Object anything = new Label("start");
    public static Label label = new Label("first");
    public static int[] sizes = new int[1];
    public static IntOp op = x -> x + 1;
    public static Label? maybe = null;

    public static function describe(): string {
        return "" + count + " " + ratio + " " + enabled + " " + name + " " + boxed.getValue() + " " +
               label.text + " " + sizes.length + " " + op.apply(10);
    }
}

Class cls = Class::forName("Config");
print("before: " + Config::describe());

Object[] raw = new Object[4];
raw[0] = new Int(7);
raw[1] = new Float(1.25);
raw[2] = new Bool(true);
raw[3] = new String("reflected");
int[] three = new int[3];
IntOp twice = x -> x * 2;

cls.getField("count").set(null, raw[0]);
cls.getField("ratio").set(null, raw[1]);
cls.getField("enabled").set(null, raw[2]);
cls.getField("name").set(null, raw[3]);
cls.getField("boxed").set(null, raw[0]);
cls.getField("anything").set(null, new Label("any"));
cls.getField("label").set(null, new Label("second"));
cls.getField("sizes").set(null, three);
cls.getField("op").set(null, twice);
cls.getField("maybe").set(null, new Label("present"));

print("after: " + Config::describe());
print("direct: " + Config::count + " " + Config::name + " " + Config::label.text);
print("get count: " + cls.getField("count").get(null));
print("get name: " + cls.getField("name").get(null));
Label read = (Label) cls.getField("label").get(null);
print("get label: " + read.text);
print("get maybe present: " + (cls.getField("maybe").get(null) != null));
cls.getField("maybe").set(null, null);
print("maybe cleared: " + (Config::maybe == null));

Field countField = cls.getField("count");
int total = 0;
for (int i = 0; i < 2000; i = i + 1) {
    raw[0] = new Int(i);
    countField.set(null, raw[0]);
    total = total + Config::count + (int) countField.get(null);
}
print("loop total: " + total);

// Expected output:
// before: 1 0.5 false none 2 first 1 11
// after: 7 1.25 true reflected 7 second 3 20
// direct: 7 reflected second
// get count: 7
// get name: reflected
// get label: second
// get maybe present: true
// maybe cleared: true
// loop total: 3998000
