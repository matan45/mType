/**
 * Represents an operation that accepts two input arguments and returns no result.
 * Single-method functional interface (SAM); a lambda may be assigned directly.
 * Used by Map.forEachEntry (MYT-575).
 *
 * @param T the type of the first argument to the operation
 * @param U the type of the second argument to the operation
 *
 * Example:
 *   BiConsumer<String, Int> show = (k, v) -> print(k.getValue() + "=" + v.getValue());
 */
interface BiConsumer<T, U> {
    /**
     * Performs this operation on the given arguments.
     */
    function accept(T t, U u): void;
}
