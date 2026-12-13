// MYT-542: getFields() lists public fields along the superclass chain, own
// first (instance, then static, in declaration order), then each ancestor's.
// A name declared at a closer level hides the same name farther up: Mid's
// `tag` hides Base's, so Leaf lists Mid's `tag` once; Base's private `secret`
// is not listed.
import * from "../../lib/reflect/Class.mt";

class Base {
    public int a;
    public int tag;
    private int secret;
    public static int counter;

    public constructor() {
        this.a = 1;
        this.tag = 2;
        this.secret = 3;
    }
}

class Mid extends Base {
    public int tag;
    public int b;

    public constructor() : super() {
        this.tag = 4;
        this.b = 5;
    }
}

class Leaf extends Mid {
    public int c;

    public constructor() : super() {
        this.c = 6;
    }
}

Field[] fields = Class::forName("Leaf").getFields();
print("count: " + fields.length);
for (int i = 0; i < fields.length; i = i + 1) {
    print(fields[i].getName() + " from " + __reflect_getName(fields[i].getDeclaringClassHandle()));
}

Field[] declared = Class::forName("Leaf").getDeclaredFields();
print("declared count: " + declared.length);

// Expected output:
// count: 5
// c from Leaf
// tag from Mid
// b from Mid
// a from Base
// counter from Base
// declared count: 1
