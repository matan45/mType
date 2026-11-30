import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Bool.mt";

// Unbounded wildcard (?)
class Holder<T> {
    T data;

    public function setData(T d): void {
        data = d;
    }

    public function hasData(): Bool {
        return new Bool(data != null);
    }
}

// MYT-600: generic type arguments are invariant, so a Holder<Object> parameter no
// longer accepts a Holder<String>; the bounded type parameter states the intent.
function <T> checkHolder(Holder<T> holder): void {
    if (holder.hasData()) {
        print("Has data");
    } else {
        print("No data");
    }
}

function main(): void {
    Holder<String> strHolder = new Holder<String>();
    strHolder.setData(new String("test"));

    Holder<Int> intHolder = new Holder<Int>();
    intHolder.setData(new Int(42));

    // Unbounded wildcard - can check any holder
    checkHolder(strHolder);
    checkHolder(intHolder);
}

main();
