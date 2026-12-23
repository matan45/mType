// MYT-718: Tag is a class in KindLib.
interface Tag {
    function text(): string;
}

class Label implements Tag {
    public constructor() { }
    public function text(): string { return "program tag"; }
}

class App {
    public static function main(): void { Tag tag = new Label(); print(tag.text()); }
}
