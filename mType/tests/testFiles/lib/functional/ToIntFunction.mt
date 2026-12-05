/**
 * A function that produces an int (MYT-577). Single-method functional interface
 * (SAM); a lambda may be assigned directly. Used by Stream.sumInt.
 *
 * Example:
 *   ToIntFunction<String> len = s -> s.length();
 */
interface ToIntFunction<T> {
    function applyAsInt(T t): int;
}
