// MYT-572 / MYT-615: a null function that reaches a stream operation at run
// time is rejected by the operation with IllegalArgumentException, when the
// operation is called. A `Predicate<Int>?` argument no longer compiles
// (MYT-615; see the stream/error/streamNull*.mt fixtures), so the nulls here
// are fields that nothing has set, which the compiler does not track.

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(3));
list.add(new Int(1));
list.add(new Int(2));

class Unset {
    public Predicate<Int> predicate;
    public Consumer<Int> consumer;
    public Comparator<Int> comparator;
    public Function<Int, Int> mapper;
    public Function<Int, Stream<Int>> streams;
}
Unset unset = new Unset();

try { list.stream().filter(unset.predicate); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().forEach(unset.consumer); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().anyMatch(unset.predicate); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().allMatch(unset.predicate); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().noneMatch(unset.predicate); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().sorted(unset.comparator); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().map(unset.mapper); } catch (IllegalArgumentException e) { print(e.getMessage()); }
try { list.stream().flatMap(unset.streams); } catch (IllegalArgumentException e) { print(e.getMessage()); }

// Expected output:
// Stream.filter: predicate cannot be null
// Stream.forEach: action cannot be null
// Stream.anyMatch: predicate cannot be null
// Stream.allMatch: predicate cannot be null
// Stream.noneMatch: predicate cannot be null
// Stream.sorted: comparator cannot be null
// Stream.map: mapper cannot be null
// Stream.flatMap: mapper cannot be null
