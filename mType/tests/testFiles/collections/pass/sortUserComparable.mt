// MYT-576: a user class (and a value class) implementing Comparable<Self>
// sorts with naturalOrder and with Stream.sorted().
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/stream/Stream.mt";

class Version implements Comparable<Version> {
    public int major;
    public int minor;
    constructor(int major, int minor) { this.major = major; this.minor = minor; }
    public function compareTo(Version other): int {
        if (this.major != other.major) { return this.major - other.major; }
        return this.minor - other.minor;
    }
    public function toString(): string { return this.major + "." + this.minor; }
}

value class Money implements Comparable<Money> {
    int cents;
    constructor(int cents) { this.cents = cents; }
    public function compareTo(Money other): int { return this.cents - other.cents; }
    public function toString(): string { return "$" + this.cents; }
}

ArrayList<Version> vs = new ArrayList<Version>();
vs.add(new Version(2, 1));
vs.add(new Version(1, 9));
vs.add(new Version(2, 0));
vs.add(new Version(1, 10));
vs.sort(Comparators::naturalOrder<Version>());
print("versions: " + vs.toString());

ArrayList<Money> ms = new ArrayList<Money>();
ms.add(new Money(300));
ms.add(new Money(5));
ms.add(new Money(40));
Money[] sortedMoney = ms.stream().sorted().toArray();
string out = "";
for (int i = 0; i < sortedMoney.length; i++) {
    out = out + sortedMoney[i].toString() + " ";
}
print("money via Stream.sorted(): " + out);

// Expected output:
// versions: [1.9, 1.10, 2.0, 2.1]
// money via Stream.sorted(): $5 $40 $300
