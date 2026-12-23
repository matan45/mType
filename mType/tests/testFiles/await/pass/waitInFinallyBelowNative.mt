import * from "../../lib/primitives/Int.mt";

import * from "../../lib/exceptions/Exception.mt";

// A finally block runs with an exception pending; a native callback in it
// waits. The exception goes on afterwards, and the caller's state is intact.
function async slow(int i): Promise<Int> { await delay(1); return new Int(i); }

class Label {
    private int id;
    public constructor(int id) { this.id = id; }
    public function toString(): string {
        string text = "";
        try {
            Promise<Int> p = slow(this.id);
            text = "label" + this.id;
        } finally {
            Promise<Int> q = slow(this.id);
        }
        return text;
    }
}

function risky(int i): string {
    Label l = new Label(i);
    string log = "";
    try {
        if (i % 2 == 1) { throw new Exception("odd " + l); }
        log = log + "even " + l;
    } finally {
        log = log + " finally " + l;
        print("in finally: " + log);
    }
    return log;
}

for (int i = 0; i < 4; i++) {
    try {
        print(risky(i));
    } catch (Exception e) {
        print("caught " + e.getMessage());
    }
}
