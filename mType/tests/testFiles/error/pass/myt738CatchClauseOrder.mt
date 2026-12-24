// MYT-738: the first catch clause that fits takes the exception, in functions
// with many try statements too.
import * from "../../lib/exceptions/Exception.mt";

class First extends Exception { public constructor(string m) : super(m) {} }
class Second extends First { public constructor(string m) : super(m) {} }

function many(int k): string {
    string s = "";
    try { if (k == 0) { throw new Second("s"); } } catch (Second e) { s = s + "a0"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 1) { throw new Second("s"); } } catch (Second e) { s = s + "a1"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 2) { throw new Second("s"); } } catch (Second e) { s = s + "a2"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 3) { throw new Second("s"); } } catch (Second e) { s = s + "a3"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 4) { throw new Second("s"); } } catch (Second e) { s = s + "a4"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 5) { throw new Second("s"); } } catch (Second e) { s = s + "a5"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 6) { throw new Second("s"); } } catch (Second e) { s = s + "a6"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 7) { throw new Second("s"); } } catch (Second e) { s = s + "a7"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 8) { throw new Second("s"); } } catch (Second e) { s = s + "a8"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 9) { throw new Second("s"); } } catch (Second e) { s = s + "a9"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 10) { throw new Second("s"); } } catch (Second e) { s = s + "a10"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 11) { throw new Second("s"); } } catch (Second e) { s = s + "a11"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 12) { throw new Second("s"); } } catch (Second e) { s = s + "a12"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 13) { throw new Second("s"); } } catch (Second e) { s = s + "a13"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 14) { throw new Second("s"); } } catch (Second e) { s = s + "a14"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 15) { throw new Second("s"); } } catch (Second e) { s = s + "a15"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 16) { throw new Second("s"); } } catch (Second e) { s = s + "a16"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 17) { throw new Second("s"); } } catch (Second e) { s = s + "a17"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 18) { throw new Second("s"); } } catch (Second e) { s = s + "a18"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 19) { throw new Second("s"); } } catch (Second e) { s = s + "a19"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 20) { throw new Second("s"); } } catch (Second e) { s = s + "a20"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 21) { throw new Second("s"); } } catch (Second e) { s = s + "a21"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 22) { throw new Second("s"); } } catch (Second e) { s = s + "a22"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    try { if (k == 23) { throw new Second("s"); } } catch (Second e) { s = s + "a23"; } catch (First e) { s = s + "WRONG"; } catch (Exception e) { s = s + "WRONG"; }
    return s;
}

string all = "";
for (int k = 0; k < 24; k++) { all = all + many(k); }
print(all);
try { throw new First("f"); } catch (Second e) { print("WRONG"); } catch (First e) { print("first"); } catch (Exception e) { print("WRONG"); }
try { throw new Exception("e"); } catch (Second e) { print("WRONG"); } catch (First e) { print("WRONG"); } catch (Exception e) { print("exception"); }
