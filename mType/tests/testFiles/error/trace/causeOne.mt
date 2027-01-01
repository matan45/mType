// MYT-698 follow-up: the report of an uncaught exception names the one that
// caused it, and where that one was thrown.
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Store {
    public function write(int id): void { throw new IllegalStateException("disk full at " + id); }
    public function save(int id): void {
        try {
            this.write(id);
        } catch (IllegalStateException e) {
            throw new RuntimeException("order " + id + " not saved", e);
        }
    }
}

new Store().save(7);
