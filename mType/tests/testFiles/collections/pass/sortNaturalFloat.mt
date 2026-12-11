// MYT-576: Float implements Comparable<Float> with a total order: -0.0 equals
// 0.0, NaN sorts after every number and equals NaN. Bool orders false before
// true.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";

float nan = sqrt(-1.0);
ArrayList<Float> xs = new ArrayList<Float>();
float[] values = [2.5, nan, -1.0, 0.0, 10.0, nan, -0.5];
for (int i = 0; i < values.length; i++) {
    xs.add(new Float(values[i]));
}
xs.sort(Comparators::naturalOrder<Float>());
string out = "";
for (int i = 0; i < xs.size(); i++) {
    float v = xs.get(i).getValue();
    if (v != v) {
        out = out + "NaN ";
    } else {
        out = out + v + " ";
    }
}
print("ascending: " + out);
print("NaN vs NaN: " + new Float(nan).compareTo(new Float(nan)) + ", NaN vs 1: " + new Float(nan).compareTo(new Float(1.0)));
print("-0.0 vs 0.0: " + new Float(-0.0).compareTo(new Float(0.0)));

ArrayList<Bool> flags = new ArrayList<Bool>();
flags.add(new Bool(true));
flags.add(new Bool(false));
flags.add(new Bool(true));
flags.sort(Comparators::naturalOrder<Bool>());
print("bools: " + flags.toString());

// Expected output:
// ascending: -1 -0.5 0 2.5 10 NaN NaN
// NaN vs NaN: 0, NaN vs 1: 1
// -0.0 vs 0.0: 0
// bools: [false, true, true]
