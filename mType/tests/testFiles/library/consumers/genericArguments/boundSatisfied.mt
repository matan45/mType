// MYT-731: bounds of a library class.
class Mine implements LibNamed { public function name(): string { return "mine"; } }
LibBounded<Mine> b = new LibBounded<Mine>();
class More<T extends Mine> { public LibBounded<T>? inner; }
