class Box { public constructor() {} private static function hidden(): int { return 1; } }
print("before");
print(Box::hidden()); // here
