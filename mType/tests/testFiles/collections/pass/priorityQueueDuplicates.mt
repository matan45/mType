// MYT-586 AC2: elements that compare equal all come out. Records with equal
// priority are distinct objects; every one is dequeued, grouped by priority.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/primitives/Int.mt";

class Task {
    public int priority;
    public string name;
    constructor(int priority, string name) { this.priority = priority; this.name = name; }
}

PriorityQueue<Task> pq = new PriorityQueue<Task>((a, b) -> a.priority - b.priority);
pq.add(new Task(2, "b1"));
pq.add(new Task(1, "a1"));
pq.add(new Task(2, "b2"));
pq.add(new Task(1, "a2"));
pq.add(new Task(3, "c1"));
pq.add(new Task(2, "b3"));
int ones = 0;
int twos = 0;
string prios = "";
while (!pq.isEmpty()) {
    Task t = pq.dequeue();
    prios = prios + t.priority;
    if (t.priority == 1) { ones = ones + 1; }
    if (t.priority == 2) { twos = twos + 1; }
}
print("priorities " + prios + ", ones " + ones + ", twos " + twos);

PriorityQueue<Int> same = PriorityQueue::natural<Int>();
for (int i = 0; i < 5; i = i + 1) { same.enqueue(7); }
print("five equal values: " + same.size() + " " + same.dequeue() + " " + same.size());

// Expected output:
// priorities 112223, ones 2, twos 3
// five equal values: 5 7 4
