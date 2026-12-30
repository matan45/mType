import * from "../../lib/reflect/Class.mt";

annotation Uses {
    Class[] types;
    int[] weights;
    float[] ratios = [1, 2.5];
    string[] names;
    string? optional = null;
}

class A { }

class B { }

@Uses(types = [A, B], weights = [3, 5], names = ["left", "right"])
class Target { }

Annotation? uses = Class::forName("Target").getAnnotation("Uses");
if (uses != null) {
    Class[] types = uses.getClassValues("types");
    print(types[0].getName() + " " + uses.getClassNames("types")[1]);   // A B
    print(uses.getIntArray("weights")[1]);                              // 5
    print(uses.getFloatArray("ratios")[1]);                             // 2.5: the default
    print(uses.getStringArray("names")[0]);                             // left
    print(uses.isNull("optional"));                                     // true
}
