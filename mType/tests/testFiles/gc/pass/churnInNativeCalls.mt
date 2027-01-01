// Cyclic garbage that is made in calls from native code: by the host, and by
// Method.invoke. Nothing but the instruction loop of such a call can have it
// collected.
import * from "../../lib/reflect/Class.mt";
import { Int } from "../../lib/primitives/Int.mt";

class Node {
    public Node? other = null;
    public int n;
    public constructor(int n) { this.n = n; }
}

class Work {
    public constructor() { }

    public static function dropPair(): void {
        Node a = new Node(1);
        Node b = new Node(2);
        a.other = b;
        b.other = a;
    }

    public static function churn(int pairs): Int {
        for (int i = 0; i < pairs; i++) { Work::dropPair(); }
        return new Int(pairs);
    }

    // `node` is held by the arguments of the call alone.
    public function churnAround(Node node): bool {
        Work::churn(3000);
        return isWhole(node);
    }
}

// A host calls onUpdate() in every frame, and nothing else.
class Game {
    private Node kept;
    private int frames = 0;
    public constructor() { this.kept = makePair(0); }

    public function onUpdate(): void {
        for (int i = 0; i < 10; i++) { Work::dropPair(); }
        this.frames = this.frames + 1;
        this.kept = makePair(this.frames);
    }

    public function isIntact(int frames): bool {
        return this.frames == frames && this.kept.n == frames && isWhole(this.kept);
    }
}

function dropPair(): void { Work::dropPair(); }

function churn(int pairs): void { Work::churn(pairs); }

function churnByInvoke(int pairs): void {
    Class::forName("Work").getMethod("churn", 1).invoke(null, [new Int(pairs)]);
}

function makePair(int n): Node {
    Node a = new Node(n);
    Node b = new Node(n + 1);
    a.other = b;
    b.other = a;
    return a;
}

function isWhole(Node node): bool {
    Node? other = node.other;
    if (other == null) { return false; }
    return other.n == node.n + 1 && other.other == node;
}

// The native churns, and looks at its argument after that.
function keptByNative(): bool {
    return isWhole(__native__test_churnAround(makePair(5)));
}

function keptByInvoke(): bool {
    Object whole = Class::forName("Work").getMethod("churnAround", 1).invoke(new Work(), [makePair(7)]);
    return whole.toString() == "true";
}
