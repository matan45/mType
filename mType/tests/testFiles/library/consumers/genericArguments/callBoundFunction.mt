// MYT-43
class Named implements LibNamed { public constructor() { } public function name(): string { return "named"; } }
string text = libDescribe(new Named());
