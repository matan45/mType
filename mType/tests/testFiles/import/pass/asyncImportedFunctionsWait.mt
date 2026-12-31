// MYT-686: a program without one await calls an imported function that waits;
// its caller goes on, and the program ends when the call has ended.
import * from "./asyncImportedFunctions.mt";

Counter counter = new Counter();
counter.countTwice("first");
countWithout(counter, "second");
print("script ends with " + counter.total);
