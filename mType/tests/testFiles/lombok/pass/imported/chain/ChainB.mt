// MYT-652 helper: the middle of the chain; reads the synthesized getters.
import * from "ChainC.mt";

class ChainMiddle {
    public static function describe(ChainItem item): string {
        return item.getLabel() + "#" + item.getRank();
    }
}
