// MYT-588 AC4: loads the three unmodifiable wrappers for the registry check
// in CollectionsTestSuite (checkUnmodifiableWrappers): each must declare
// every method of List / Set / Map and their parent interfaces itself.
import * from "../../lib/collections/UnmodifiableList.mt";
import * from "../../lib/collections/UnmodifiableSet.mt";
import * from "../../lib/collections/UnmodifiableMap.mt";

print("loaded");
