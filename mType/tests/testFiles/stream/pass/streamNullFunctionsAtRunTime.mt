// MYT-572 / MYT-615: a null function that reaches a stream operation at run
// time is rejected by the operation with IllegalArgumentException, when the
// operation is called. A `Predicate<Int>?` argument no longer compiles
// (MYT-615; see the stream/error/streamNull*.mt fixtures), so the nulls here
// are unset elements of arrays, which the compiler does not track.

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(3));
list.add(new Int(1));
list.add(new Int(2));

Predicate<Int>[] predicates = new Predicate<Int>[1];
Consumer<Int>[] consumers = new Consumer<Int>[1];
Comparator<Int>[] comparators = new Comparator<Int>[1];

try { list.stream().filter(predicates[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().forEach(consumers[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().anyMatch(predicates[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().allMatch(predicates[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().noneMatch(predicates[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().sortedWith(comparators[0]); } catch (IllegalArgumentException e) { print(e.getMessage()); }

// Expected output:
// Stream.filter: predicate cannot be null
// Stream.forEach: action cannot be null
// Stream.anyMatch: predicate cannot be null
// Stream.allMatch: predicate cannot be null
// Stream.noneMatch: predicate cannot be null
// Stream.sortedWith: comparator cannot be null
