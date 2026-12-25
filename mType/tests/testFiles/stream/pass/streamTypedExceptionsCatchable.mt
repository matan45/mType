// MYT-572: stream misuse throws typed exceptions a script can catch:
// IllegalStateException for reuse (after a terminal or an intermediate
// operation), IllegalArgumentException for a negative limit/skip or a null
// function argument, NoSuchElementException for average() of an empty stream
// (it was sorted()'s UnsupportedOperationException before MYT-576). Arguments are
// checked when the operation is called, and a rejected call does not consume
// the stream.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

Int[] data = [new Int(1), new Int(2), new Int(3)];

Stream<Int> s1 = Streams::of<Int>(data);
s1.count();
try { s1.count(); } catch (IllegalStateException e) { print("reuse after terminal: " + e.getMessage()); }

Stream<Int> s2 = Streams::of<Int>(data);
Stream<Int> child = s2.filter(x -> x.getValue() > 1);
try { s2.count(); } catch (IllegalStateException e) { print("reuse after intermediate: " + e.getMessage()); }
print("child still works: " + child.count());

Stream<Int> s3 = Streams::of<Int>(data);
try { s3.limit(-1); } catch (IllegalArgumentException e) { print("limit(-1): " + e.getMessage()); }
try { s3.skip(-2); } catch (IllegalArgumentException e) { print("skip(-2): " + e.getMessage()); }
// A null that reaches filter() at run time: a field nothing has set. A
// `Predicate<Int>?` argument is a compile error since MYT-615.
class Unset { public Predicate<Int> predicate; }
try { s3.filter(new Unset().predicate); } catch (IllegalArgumentException e) { print("filter(null): " + e.getMessage()); }
print("rejected calls left it usable: " + s3.limit(2).count());

Stream<Int> s4 = Streams::empty<Int>();
try { s4.average(x -> x.getValue() * 1.0); } catch (NoSuchElementException e) { print("average(): " + e.getMessage()); }

int caught = 0;
Stream<Int> s5 = Streams::of<Int>(data);
s5.toArray();
try { s5.toArray(); } catch (RuntimeException e) { caught = caught + 1; }
try { Streams::of<Int>(data).skip(-1); } catch (RuntimeException e) { caught = caught + 1; }
print("caught as RuntimeException: " + caught);

// Expected output:
// reuse after terminal: Stream has already been operated upon or closed
// reuse after intermediate: Stream has already been operated upon or closed
// child still works: 2
// limit(-1): Stream.limit: maxSize must not be negative, was -1
// skip(-2): Stream.skip: n must not be negative, was -2
// filter(null): Stream.filter: predicate cannot be null
// rejected calls left it usable: 2
// average(): Stream.average: stream is empty
// caught as RuntimeException: 2
