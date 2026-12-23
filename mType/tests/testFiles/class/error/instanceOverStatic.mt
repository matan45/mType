class Base { public static function m(int n): string { return "static"; } }
class Sub extends Base { public function m(int n): string { return "instance"; } }
