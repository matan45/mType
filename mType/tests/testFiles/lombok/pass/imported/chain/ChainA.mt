// MYT-652 helper: imports ChainB, which imports ChainC (the @Data class), and
// calls the synthesized setters itself.
import * from "ChainB.mt";

class ChainFactory {
    public static function make(string label, int rank): ChainItem {
        ChainItem item = new ChainItem();
        item.setLabel(label);
        item.setRank(rank);
        return item;
    }
}
