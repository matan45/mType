// MYT-652: a @Data class two imports away (ChainA -> ChainB -> ChainC). It is
// also imported directly: one module, synthesized once (no duplicate members).
import * from "imported/chain/ChainA.mt";
import * from "imported/chain/ChainB.mt";
import * from "imported/chain/ChainC.mt";

ChainItem item = ChainFactory::make("gold", 1);
print(ChainMiddle::describe(item));
item.setRank(2);
print(item.getRank());
print(item.toString());
