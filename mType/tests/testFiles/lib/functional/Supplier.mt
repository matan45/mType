/**
 * Supplies values with no input (MYT-579). Single-method functional interface
 * (SAM); a lambda may be assigned directly. Used by Streams::generate.
 *
 * Example:
 *   Supplier<Int> zero = () -> new Int(0);
 */
interface Supplier<T> {
    function get(): T;
}
