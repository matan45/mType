// MYT-571: every misuse of a collection throws a typed exception that a script
// can catch by its own type or as a RuntimeException. Nothing is printed by
// the library. Each line names the call and the message it threw.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

// Of Int?, so that null gets past the compiler (MYT-735) to the library's check.
ArrayList<Int?> al = new ArrayList<Int?>();
LinkedList<Int?> ll = new LinkedList<Int?>();
Stack<Int?> st = new Stack<Int?>();
ArrayQueue<Int?> aq = new ArrayQueue<Int?>();

// --- NoSuchElementException on empty collections ---
try { al.first(); } catch (NoSuchElementException e) { print("ArrayList.first: " + e.getMessage()); }
try { al.last(); } catch (NoSuchElementException e) { print("ArrayList.last: " + e.getMessage()); }
try { ll.first(); } catch (NoSuchElementException e) { print("LinkedList.first: " + e.getMessage()); }
try { ll.last(); } catch (NoSuchElementException e) { print("LinkedList.last: " + e.getMessage()); }
try { ll.removeFirst(); } catch (NoSuchElementException e) { print("LinkedList.removeFirst: " + e.getMessage()); }
try { ll.removeLast(); } catch (NoSuchElementException e) { print("LinkedList.removeLast: " + e.getMessage()); }
try { ll.peekFirst(); } catch (NoSuchElementException e) { print("LinkedList.peekFirst: " + e.getMessage()); }
try { ll.peekLast(); } catch (NoSuchElementException e) { print("LinkedList.peekLast: " + e.getMessage()); }
try { ll.pop(); } catch (NoSuchElementException e) { print("LinkedList.pop: " + e.getMessage()); }
try { ll.dequeue(); } catch (NoSuchElementException e) { print("LinkedList.dequeue: " + e.getMessage()); }
try { st.pop(); } catch (NoSuchElementException e) { print("Stack.pop: " + e.getMessage()); }
try { st.peek(); } catch (NoSuchElementException e) { print("Stack.peek: " + e.getMessage()); }
try { st.removeLast(); } catch (NoSuchElementException e) { print("Stack.removeLast: " + e.getMessage()); }
try { st.peekLast(); } catch (NoSuchElementException e) { print("Stack.peekLast: " + e.getMessage()); }
try { aq.dequeue(); } catch (NoSuchElementException e) { print("ArrayQueue.dequeue: " + e.getMessage()); }
try { aq.peek(); } catch (NoSuchElementException e) { print("ArrayQueue.peek: " + e.getMessage()); }

// --- IndexOutOfBoundsException on indexed access ---
al.add(new Int(1));
ll.add(new Int(1));
try { al.removeAt(1); } catch (IndexOutOfBoundsException e) { print("ArrayList.removeAt(1): " + e.getMessage()); }
try { al.get(-1); } catch (IndexOutOfBoundsException e) { print("ArrayList.get(-1): " + e.getMessage()); }
try { ll.get(1); } catch (IndexOutOfBoundsException e) { print("LinkedList.get(1): " + e.getMessage()); }
try { ll.set(2, new Int(5)); } catch (IndexOutOfBoundsException e) { print("LinkedList.set(2): " + e.getMessage()); }
try { ll.removeAt(-1); } catch (IndexOutOfBoundsException e) { print("LinkedList.removeAt(-1): " + e.getMessage()); }
try { ll.add(3, new Int(5)); } catch (IndexOutOfBoundsException e) { print("LinkedList.add(3): " + e.getMessage()); }

// --- IllegalArgumentException on null ---
List<Int?> li = al;
Deque<Int?> dq = st;
Queue<Int?> qu = aq;
try { li.add(null); } catch (IllegalArgumentException e) { print("List.add(null): " + e.getMessage()); }
try { li.contains(null); } catch (IllegalArgumentException e) { print("List.contains(null): " + e.getMessage()); }
try { dq.push(null); } catch (IllegalArgumentException e) { print("Deque.push(null): " + e.getMessage()); }
try { qu.enqueue(null); } catch (IllegalArgumentException e) { print("Queue.enqueue(null): " + e.getMessage()); }
List<Int?> ln = ll;
try { ln.indexOf(null); } catch (IllegalArgumentException e) { print("LinkedList.indexOf(null): " + e.getMessage()); }

// --- NoSuchElementException from iterators past the end ---
Iterator<Int?> it = al.iterator();
it.next();
try { it.next(); } catch (NoSuchElementException e) { print("ListIterator.next: " + e.getMessage()); }

// --- every one of them is also a RuntimeException ---
int caught = 0;
try { st.pop(); } catch (RuntimeException e) { caught = caught + 1; }
try { al.get(5); } catch (RuntimeException e) { caught = caught + 1; }
try { li.add(null); } catch (RuntimeException e) { caught = caught + 1; }
print("caught as RuntimeException: " + caught);
print("sizes unchanged: " + al.size() + " " + ll.size() + " " + st.size() + " " + aq.size());

// Expected output:
// ArrayList.first: ArrayList.first: list is empty
// ArrayList.last: ArrayList.last: list is empty
// LinkedList.first: LinkedList.first: list is empty
// LinkedList.last: LinkedList.last: list is empty
// LinkedList.removeFirst: LinkedList.removeFirst: list is empty
// LinkedList.removeLast: LinkedList.removeLast: list is empty
// LinkedList.peekFirst: LinkedList.peekFirst: list is empty
// LinkedList.peekLast: LinkedList.peekLast: list is empty
// LinkedList.pop: LinkedList.pop: list is empty
// LinkedList.dequeue: LinkedList.dequeue: list is empty
// Stack.pop: Stack.pop: stack is empty
// Stack.peek: Stack.peek: stack is empty
// Stack.removeLast: Stack.removeLast: stack is empty
// Stack.peekLast: Stack.peekLast: stack is empty
// ArrayQueue.dequeue: ArrayQueue.dequeue: queue is empty
// ArrayQueue.peek: ArrayQueue.peek: queue is empty
// ArrayList.removeAt(1): Index 1 out of bounds for size 1
// ArrayList.get(-1): Index -1 out of bounds for size 1
// LinkedList.get(1): Index 1 out of bounds for size 1
// LinkedList.set(2): Index 2 out of bounds for size 1
// LinkedList.removeAt(-1): Index -1 out of bounds for size 1
// LinkedList.add(3): Index 3 out of bounds for size 1
// List.add(null): ArrayList.add: element cannot be null
// List.contains(null): ArrayList.contains: element cannot be null
// Deque.push(null): Stack.push: element cannot be null
// Queue.enqueue(null): ArrayQueue.enqueue: element cannot be null
// LinkedList.indexOf(null): List.indexOf: element cannot be null
// ListIterator.next: Iterator has no more elements
// caught as RuntimeException: 3
// sizes unchanged: 1 1 0 0
