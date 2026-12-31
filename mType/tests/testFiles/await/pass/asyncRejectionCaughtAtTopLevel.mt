// MYT-687: a real exception out of an async function, awaited by the script
// itself inside try and catch: rejected before and after a wait.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import { Int } from "../../lib/primitives/Int.mt";

function async refuse(string why, int wait): Promise<Int> {
    if (wait > 0) { await delay(wait); }
    throw new IllegalStateException(why);
}

int cleaned = 0;
try { print((await refuse("at once", 0)).getValue()); }
catch (IllegalStateException e) { print("caught " + e.getMessage()); }
finally { cleaned++; }
try { print((await refuse("later", 2)).getValue()); }
catch (Exception e) { print("caught " + e.getMessage()); }
finally { cleaned++; }
Promise<Int> stored = refuse("stored", 0);
try { await stored; } catch (IllegalStateException e) { print("caught " + e.getMessage()); }
print("cleaned " + cleaned);
