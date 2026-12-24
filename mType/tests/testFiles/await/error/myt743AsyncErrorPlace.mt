// MYT-743: an error of the run time in an async body keeps its code and its
// place on the way to the awaiting code (it was an "async function error").
import * from "../../lib/primitives/Bool.mt";

function async compare(string a, string b): Promise<Bool> {
    return new Bool(a >= b);
}

Bool result = await compare("a", "b");
print("never");
