// What never runs is checked like all other code.
import * from "../../lib/exceptions/Exception.mt";

function f(): int {
    throw new Exception("e");
    int x = "a";
}
try { print(f()); } catch (Exception e) { print("caught"); }
