// A store to a global of an imported file declares no variable: it is not an
// unused one (MT-W2001).
import * from "./storeToImportedGlobal/counter.mt";

if (readCounter() == 0) {
    counter = 5;
}
print(readCounter());
