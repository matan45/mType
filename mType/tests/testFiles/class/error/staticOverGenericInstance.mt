class Apple { }
class Shelf<T> { public function put(T item): string { return "instance"; } }
class Middle<T> extends Shelf<T> { }
class Apples extends Middle<Apple> { public static function put(Apple item): string { return "static"; } }
