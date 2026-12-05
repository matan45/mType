/**
 * Collector<T, R> (MYT-578): a single-use sink that Stream.collect feeds every
 * element to (accumulate) and then asks for the result (finish). It holds its
 * own state; each Collectors:: call returns a new one, and using one for a
 * second stream throws IllegalStateException.
 *
 * Two type parameters, not Java's three: wildcards do not exist, so the hidden
 * accumulator type cannot be expressed.
 *
 * IMPORT RULE: this file imports no collection, so Stream.mt can depend on it
 * (see the rule in Stream.mt). Collectors.mt, which builds collections, is
 * imported only by scripts.
 */
interface Collector<T, R> {
    // Receives one stream element, in order.
    function accumulate(T item): void;

    // Returns the result after the last element.
    function finish(): R;
}
