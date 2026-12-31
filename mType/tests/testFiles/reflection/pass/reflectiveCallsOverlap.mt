// MYT-686: Method.invoke and a direct call of the same async method, awaited
// and not awaited, overlap in one order.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

class Trace { public static string text = ""; }

class Service {
    public function async step(Int n): Promise<Int> {
        Trace::text = Trace::text + "a" + n + " ";
        await delay(2);
        Trace::text = Trace::text + "b" + n + " ";
        if (n.getValue() == 3) { throw new Exception("step 3"); }
        return n.getValue() * 10;
    }
}

function async main(): Promise<void> {
    Service service = new Service();
    Method step = service.getClass().getMethod("step", 1);
    Object[] one = [new Int(1)];
    Object[] three = [new Int(3)];
    Object[] four = [new Int(4)];
    Object first = step.invoke(service, one);
    Promise<Int> second = service.step(new Int(2));
    Object third = step.invoke(service, three);
    step.invoke(service, four);
    print("called: " + Trace::text);
    Object got = await first;
    print(got + " " + (await second).getValue());
    try { await third; print("no exception"); } catch (Exception e) { print("caught " + e.getMessage()); }
    await delay(20);
    print("then: " + Trace::text);
}

main();
