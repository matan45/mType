// MYT-742: private to this file, but a second area(int) in a program that imports Area.mt too.
private function area(int width): int { return width; }

function twice(int width): int { return area(width) * 2; }
