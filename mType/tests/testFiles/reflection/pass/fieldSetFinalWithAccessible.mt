// MYT-553 (D1): an instance final field is written by Field.set only after
// setAccessible(true) (Java); the write is what compiled code then reads.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Ticket {
    public final int id;

    public constructor(int id) {
        this.id = id;
    }

    public function show(): string {
        return "ticket " + this.id;
    }
}

Ticket ticket = new Ticket(1);
Field id = Class::forName("Ticket").getField("id");
print("isFinal: " + id.isFinal());
try {
    id.set(ticket, new Int(2));
    print("FAIL: set returned");
} catch (IllegalAccessException e) {
    print("without setAccessible: " + e.getMessage());
}
print("unchanged: " + ticket.show());

id.setAccessible(true);
id.set(ticket, new Int(3));
print("with setAccessible: " + ticket.show() + " " + id.get(ticket));

// Expected output:
// isFinal: true
// without setAccessible: Cannot modify final field Ticket.id. Call setAccessible(true) first.
// unchanged: ticket 1
// with setAccessible: ticket 3 3
