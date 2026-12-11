// MYT-614 (item 1): for-each over a field declared with an interface type,
// read as `this.items` and through another object (`basket.items`).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

class Basket {
    public List<Int> items;

    public constructor(List<Int> items) {
        this.items = items;
    }

    public function total(): int {
        int s = 0;
        for (Int v : this.items) {
            s = s + v.getValue();
        }
        return s;
    }
}

function main(): void {
    List<Int> arrayBacked = new ArrayList<Int>();
    arrayBacked.add(1);
    arrayBacked.add(2);
    Basket a = new Basket(arrayBacked);
    print("this.items over ArrayList: " + a.total());

    List<Int> linkBacked = new LinkedList<Int>();
    linkBacked.add(10);
    linkBacked.add(20);
    Basket b = new Basket(linkBacked);
    print("this.items over LinkedList: " + b.total());

    int outside = 0;
    for (Int v : b.items) {
        outside = outside + v.getValue();
    }
    print("basket.items: " + outside);
}
main();

// Expected output:
// this.items over ArrayList: 3
// this.items over LinkedList: 30
// basket.items: 30
