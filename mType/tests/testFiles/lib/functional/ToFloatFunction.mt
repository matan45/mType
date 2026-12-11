/**
 * A function that produces a float (MYT-577). Single-method functional
 * interface (SAM); a lambda may be assigned directly. Used by Stream.sumFloat
 * and Stream.average.
 *
 * Example:
 *   ToFloatFunction<Item> price = i -> i.price;
 */
interface ToFloatFunction<T> {
    function applyAsFloat(T t): float;
}
