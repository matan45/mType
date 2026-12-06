// MYT-586: PriorityQueue::natural<U>() orders elements that implement
// Comparable: Int, String and a user class. A user class can also be ordered
// by a key with Comparators::comparing.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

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

class Job {
    public string name;
    public Int cost;
    constructor(string name, int cost) { this.name = name; this.cost = new Int(cost); }
}

PriorityQueue<Int> ints = PriorityQueue::natural<Int>();
ints.enqueue(30); ints.enqueue(10); ints.enqueue(20);
print("Int natural: " + ints.dequeue() + " " + ints.dequeue() + " " + ints.dequeue());

PriorityQueue<String> words = PriorityQueue::natural<String>();
words.enqueue("pear"); words.enqueue("apple"); words.enqueue("mango");
print("String natural: " + words.dequeue() + " " + words.dequeue() + " " + words.dequeue());

PriorityQueue<Version> versions = PriorityQueue::natural<Version>();
versions.add(new Version(2, 0)); versions.add(new Version(1, 10)); versions.add(new Version(1, 2));
print("user Comparable: " + versions.dequeue() + " " + versions.dequeue() + " " + versions.dequeue());

PriorityQueue<Job> jobs = new PriorityQueue<Job>(Comparators::comparing<Job, Int>(j -> j.cost));
jobs.add(new Job("deploy", 5)); jobs.add(new Job("build", 3)); jobs.add(new Job("test", 4));
print("comparing(cost): " + jobs.dequeue().name + " " + jobs.dequeue().name + " " + jobs.dequeue().name);

// Expected output:
// Int natural: 10 20 30
// String natural: apple mango pear
// user Comparable: 1.2 1.10 2.0
// comparing(cost): build test deploy
