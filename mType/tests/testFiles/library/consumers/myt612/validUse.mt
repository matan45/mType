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
    if (next != null) { total = total + s.take(next); }
    Cell<Box> cell = new Cell<Box>(b);
    Box inside = cell.get();
    return total + inside.value + cell.item.value;
}
