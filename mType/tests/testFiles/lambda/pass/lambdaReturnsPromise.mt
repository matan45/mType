// MYT-744: a lambda that is not async returns the promise itself, like a
// method: from an async function, an async lambda or a variable.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/exceptions/Exception.mt";

interface Step { function run(int n): Promise<Int>; }
interface Job { function run(): Promise<void>; }
interface Lists { function make(int n): Promise<ArrayList<Int>>; }
interface Rows { function make(int n): Promise<Int[]>; }
interface Maybe { function run(int n): Promise<Int>?; }
interface MaybeInt { function run(int n): Promise<Int?>; }
interface Source<T> { function get(): T; }
interface Fetch<T> { function of(T value): Promise<T>; }

function async later(int n): Promise<Int> { await delay(1); return new Int(n); }
function async now(int n): Promise<Int> { return new Int(n); }
function async work(string text): Promise<void> { print(text); }
function async list(int n): Promise<ArrayList<Int>> {
    ArrayList<Int> values = new ArrayList<Int>();
    values.add(new Int(n));
    return values;
}
function async row(int n): Promise<Int[]> { return [new Int(n), new Int(n + 1)]; }
function async <T> same(T value): Promise<T> { return value; }
function use(Step step, int n): Promise<Int> { return step.run(n); }
function doubler(): Step { return n -> later(n * 2); }
function <T> fetcher(): Fetch<T> { return value -> same<T>(value); }

class Holder {
    public Step step;
    public constructor(Step step) { this.step = step; }
    public function reset(): void { this.step = n -> now(n + 100); }
}

function async main(): Promise<void> {
    Step call = n -> later(n);
    Step block = n -> {
        if (n > 3) { return later(n); }
        Promise<Int> small = now(n * 10);
        return small;
    };
    Step pick = n -> n > 3 ? later(n) : now(-n);
    Step inner = async n -> { await delay(1); return new Int(n + 1); };
    Step outer = n -> inner.run(n);
    print(await call.run(1) + " " + await block.run(2) + " " + await block.run(4) + " " + await pick.run(5) + " "
        + await pick.run(3) + " " + await outer.run(6));

    print(await use(n -> later(n + 1), 1) + " " + await doubler().run(4));
    Holder holder = new Holder(n -> now(n));
    print(await holder.step.run(7));
    holder.reset();
    print(await holder.step.run(7));
    Step[] steps = [n -> now(n), n -> later(n * n)];
    print(await steps[0].run(3) + " " + await steps[1].run(3));

    Job job = () -> work("work done");
    await job.run();
    Lists lists = n -> list(n);
    Rows rows = n -> row(n);
    print((await lists.make(8)).size() + " " + (await rows.make(8)).length);
    Maybe maybe = n -> n > 0 ? now(n) : null;
    print(maybe.run(0) == null);
    MaybeInt maybeInt = n -> now(n);
    print(await maybeInt.run(9));

    Source<Promise<Int>> source = () -> now(11);
    Fetch<String> fetch = text -> same<String>(text);
    print(await source.get() + " " + await fetch.of(new String("text")) + " " + await fetcher<Int>().of(new Int(12)));

    Step fails = n -> { throw new Exception("no promise"); };
    try { await fails.run(1); } catch (Exception e) { print(e.getMessage()); }

    int sum = 0;
    Step hot = n -> now(n);
    for (int i = 0; i < 5000; i++) { sum = sum + (await hot.run(1)).getValue(); }
    print(sum);
}
main();
