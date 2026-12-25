// MYT-748 error: the same for a void method, here one of the parent class.
class Bell {
    public constructor() { }
    public function ring(): void { print("ring"); }
}

class LoudBell extends Bell {
    public constructor() : super() { }
    public function text(): string { return $"bell: {super.ring()}"; }
}

print(new LoudBell().text());
