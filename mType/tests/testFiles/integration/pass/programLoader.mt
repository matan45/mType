// A cache in front of an async loader, with a retry: promises as type
// arguments, async lambdas and lambdas that give a promise.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

function async fetch(int id): Promise<String> {
    if (id < 0) { throw new IllegalArgumentException("bad id " + id); }
    return new String("item" + id);
}

function async fetchAll(int[] ids): Promise<List<String>> {
    List<String> items = new ArrayList<String>();
    for (int id : ids) { items.add(await fetch(id)); }
    return items;
}

class Cache<T> {
    private Map<Int, T> known = new HashMap<Int, T>();
    private Function<Int, Promise<T>> loader;
    private int hits = 0;

    public constructor(Function<Int, Promise<T>> loader) { this.loader = loader; }

    public function async get(Int id): Promise<T> {
        if (this.known.containsKey(id)) {
            this.hits += 1;
            return this.known.get(id);
        }
        T value = await this.loader.apply(id);
        this.known.put(id, value);
        return value;
    }

    public function getHits(): int { return this.hits; }
}

function async retry(Supplier<Promise<String>> action, int times): Promise<String?> {
    for (int i = 0; i < times; i++) {
        try {
            return await action.get();
        } catch (Exception e) {
            print("retry " + i + " " + e.getMessage());
        }
    }
    return null;
}

function async main(): Promise<void> {
    print(await fetchAll([1, 2, 3]));
    Cache<String> items = new Cache<String>(async id -> await fetch(id.getValue()));
    print(await items.get(5));
    print(await items.get(5));
    print(items.getHits());
    Cache<String> doubled = new Cache<String>(id -> fetch(id.getValue() * 2));
    print(await doubled.get(5));

    int attempt = 0;
    String? late = await retry(async () -> { attempt++; return await fetch(attempt - 3); }, 5);
    print(late);
    String? never = await retry(() -> fetch(-9), 2);
    print(never);

    Map<String, Promise<String>> pending = new HashMap<String, Promise<String>>();
    pending.put("a", fetch(1));
    print(await pending.get("a"));
    try {
        await fetch(-1);
    } catch (IllegalArgumentException e) {
        print(e.getMessage());
    }
}
await main();

// Expected output:
// [item1, item2, item3]
// item5
// item5
// 1
// item10
// retry 0 bad id -2
// retry 1 bad id -1
// item0
// retry 0 bad id -9
// retry 1 bad id -9
// null
// item1
// bad id -1
