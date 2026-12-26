// MYT-569: bootstrap for the stdlib-contract callback tests
// (stdlibContractNames, stdlibContractNativeStoreAttached in
// CollectionsTestSuite.cpp). It imports every stdlib file that defines a name
// in mType/constants/StdlibContract.hpp, so the C++ test can check each class,
// field, type parameter and method there against what the library declares.
// Declarations only: a callback bootstrap's top-level code does not run.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/internal/Node.mt";
import * from "../../lib/iterators/ListIterator.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/net/AsyncConsumer.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
// MYT-543: the reflect mirror classes reflection builds natively.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Proxy.mt";

// Hand-written equals/hashCode keep a HashMap keyed by this class on the
// script HashMap.mt path. A key class with synthesized equals/hashCode and
// only int fields would get the native shape store instead
// (SpecializedCollectionStorage::isSpecializableShape).
class GridKey {
    int row;
    int col;

    constructor(int row, int col) {
        this.row = row;
        this.col = col;
    }

    public function hashCode(): int {
        return this.row * 31 + this.col;
    }

    public function equals(GridKey other): bool {
        return this.row == other.row && this.col == other.col;
    }
}

// The native store attaches in NEW_OBJECT, so a bare constructor is enough.
function makeIntIntMap(): HashMap<Int, Int> {
    return new HashMap<Int, Int>();
}

function makeStringSet(): HashSet<String> {
    return new HashSet<String>();
}

function makeUserKeyMap(): HashMap<GridKey, Int> {
    return new HashMap<GridKey, Int>();
}

// Each *Hot(calls) runs one for-each `calls` times and returns calls * 6.
// The per-loop helper passes the JIT hot threshold, so both tiers run it.

// ArrayList source: the compiler's ArrayList fast path (fields data, count).
function sumArrayListOnce(ArrayList<Int> list): int {
    int sum = 0;
    for (Int v : list) {
        sum = sum + v.getValue();
    }
    return sum;
}

function forEachArrayListHot(int calls): int {
    ArrayList<Int> list = new ArrayList<Int>();
    list.add(1);
    list.add(2);
    list.add(3);
    int total = 0;
    for (int i = 0; i < calls; i = i + 1) {
        total = total + sumArrayListOnce(list);
    }
    return total;
}

// Plain array source: the compiler's index loop.
function sumArrayOnce(int[] xs): int {
    int sum = 0;
    for (int v : xs) {
        sum = sum + v;
    }
    return sum;
}

function forEachArrayHot(int calls): int {
    int[] xs = [1, 2, 3];
    int total = 0;
    for (int i = 0; i < calls; i = i + 1) {
        total = total + sumArrayOnce(xs);
    }
    return total;
}

// LinkedList source: GET_ITERATOR and the Iterable / Iterator protocol
// (iterator, hasNext, next, close).
function sumLinkedListOnce(LinkedList<Int> list): int {
    int sum = 0;
    for (Int v : list) {
        sum = sum + v.getValue();
    }
    return sum;
}

function forEachLinkedListHot(int calls): int {
    LinkedList<Int> list = new LinkedList<Int>();
    list.add(1);
    list.add(2);
    list.add(3);
    int total = 0;
    for (int i = 0; i < calls; i = i + 1) {
        total = total + sumLinkedListOnce(list);
    }
    return total;
}
