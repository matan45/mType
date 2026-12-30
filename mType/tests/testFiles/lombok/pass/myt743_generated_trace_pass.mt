// MYT-743: the frames of generated members name the annotation's line, from
// source and from a .mtc.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/Exception.mt";

class Boom {
    public constructor() {}
    public function toString(): string { throw new Exception("boom"); }
}

@ToString
class Holder {
    public Boom b;
    public constructor(Boom b) { this.b = b; }
}

@Data
class Pair {
    private Holder left;
    private int right;
}

@Builder
class Checked {
    public int v;
    public constructor(int v) {
        if (v < 0) { throw new Exception("negative"); }
        this.v = v;
    }
}

function text(Object o): string { return o.toString(); }

try { text(new Holder(new Boom())); } catch (Exception e) { print(e.getStackTrace()); }

Pair pair = new Pair();
pair.setLeft(new Holder(new Boom()));
try { text(pair); } catch (Exception e) { print(e.getStackTrace()); }

try { Checked::builder().v(-1).build(); } catch (Exception e) { print(e.getStackTrace()); }
print("done");
