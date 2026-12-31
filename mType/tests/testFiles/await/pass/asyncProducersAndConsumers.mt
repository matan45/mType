// Workers take their jobs from one list and wait inside each: the short jobs of
// one worker overtake the long job of another; at most two run at once.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

// Waits that end one after the other: who waits for the same one goes on in the
// order of waiting, however long the machine takes in between.
class Rounds {
    public Promise<void>[] all;
    public constructor(int count) {
        this.all = new Promise<void>[count];
        this.all[0] = delay(5);
        for (int i = 1; i < count; i++) { this.all[i] = Rounds::after(this.all[i - 1]); }
    }
    private static function async after(Promise<void> before): Promise<void> { await before; await delay(1); }
}

class Queue {
    private ArrayList<Int> jobs = new ArrayList<Int>();
    private int running = 0;
    public int most = 0;
    public string log = "";
    private Rounds rounds = new Rounds(10);
    // A job waits for the round of its number.
    public constructor(int[] numbers) { for (int job : numbers) { this.jobs.add(new Int(job)); } }
    public function async worker(string name): Promise<Int> {
        int done = 0;
        while (this.jobs.size() > 0) {
            int job = this.jobs.removeAt(0).getValue();
            this.running = this.running + 1;
            if (this.running > this.most) { this.most = this.running; }
            await this.rounds.all[job];
            this.running = this.running - 1;
            this.log += name + job + " ";
            done = done + 1;
        }
        return done;
    }
}

function async main(): Promise<void> {
    Queue queue = new Queue([9, 1, 2, 3, 4]);
    Promise<Int> a = queue.worker("a");
    Promise<Int> b = queue.worker("b");
    print((await a).getValue() + " " + (await b).getValue() + ", most " + queue.most);
    print(queue.log);
}

main();
