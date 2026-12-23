// A static method with the name and parameters of an inherited instance method:
// sub.m() and base.m() on one object would run different methods.
class Base { public function m(int n): string { return "instance"; } }
class Sub extends Base { public static function m(int n): string { return "static"; } }
