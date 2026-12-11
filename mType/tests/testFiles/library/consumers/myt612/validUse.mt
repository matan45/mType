// MYT-612: compiled against the myt612LibraryMemberTypes library stubs.
// Every use matches the declared member types, so it compiles.
function use(Holder h, Source s): int {
    int n = h.count;
    Box b = h.get();
    Box made = Holder::make();
    Box[] all = h.many;
    h.put(b);
    h.putMaybe(h.find(1));  // MYT-613: a nullable argument for a `Box?` parameter
    Box wrapped = Holder::wrap(b);
    Box? m = h.find(1);
    int total = n + b.value + made.value + all.length + wrapped.value - wrapped.value;
    if (m != null) { total = total + m.value; }
    Box? next = s.next();
    if (next != null) { total = total + s.take(next) + s.take(next, 2); }  // MYT-581 overloads
    Cell<Box> cell = new Cell<Box>(b);
    Box inside = cell.get();
    // MYT-631: `peek` does not change the value object, so a final variable
    // may call it; `bump` needs a variable that can take the changed value.
    final Tally fixed = new Tally(1);
    Tally counted = new Tally(1);
    counted.bump();
    return total + inside.value + cell.item.value + fixed.peek() + counted.peek();
}
