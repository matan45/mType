// MYT-588 AC3: Lists::unmodifiable is a VIEW: a change made through the
// wrapped list shows through it, every read delegates, and every mutating
// method throws UnsupportedOperationException, including the MYT-574 ones
// (add(index, item), removeIf, addRange, removeAll, retainAll, sort, reverse).
import * from "../../lib/utils/Lists.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

ArrayList<Int> base = new ArrayList<Int>();
base.add(3);
base.add(1);
List<Int> view = Lists::unmodifiable<Int>(base);
base.add(2);
print("reads through: " + view.toString() + " size " + view.size() + " last " + view.last() + " subList " + view.subList(0, 2).toString());
int refused = 0;
try { view.add(4); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.add(0, 4); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.set(0, 4); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.remove(3); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.removeAt(0); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.clear(); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.removeIf(x -> false); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.addRange(base); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.removeAll(base); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.retainAll(base); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.sort((a, b) -> a.getValue() - b.getValue()); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.reverse(); } catch (UnsupportedOperationException e) { refused = refused + 1; }
try { view.subList(0, 1).add(9); } catch (UnsupportedOperationException e) { refused = refused + 1; }
print("refused " + refused + " of 13 writes; base unchanged: " + base.toString());

// Expected output:
// reads through: [3, 1, 2] size 3 last 2 subList [3, 1]
// refused 13 of 13 writes; base unchanged: [3, 1, 2]
