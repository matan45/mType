// print() of an Int, a Float or a Bool that is null writes "null", as it does
// for a String or any other object. It failed with "Cannot call method
// 'getValue' on null object".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";

function find(Map<String, Int> stock, string name): Int? { return stock.get(name); }

Map<String, Int> stock = new HashMap<String, Int>();
stock.put("apple", 3);
print(stock.get("apple"));
print(stock.get("pear"));
Int? none = null;
Float? weight = null;
Bool? ripe = null;
print(none);
print(weight);
print(ripe);
Float[] weights = new Float[2];
weights[0] = 1.5;
print(weights[0]);
print(weights[1]);
for (int i = 0; i < 6; i++) { print(find(stock, i % 2 == 0 ? "apple" : "fig")); }

// Expected output:
// 3
// null
// null
// null
// null
// 1.5
// null
// 3
// null
// 3
// null
// 3
// null
