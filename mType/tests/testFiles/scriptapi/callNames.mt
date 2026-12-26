// MYT-750: what a host may call by a name (ScriptApiNativeTestSuite_CallNames.cpp).
class Apple { public int weight = 7; }

class Bag {
    public function put(int n): string { return "int"; }
    public function put(string s): string { return "string"; }
    public function put(Apple apple): string { return "Apple"; }
    public function keep(Apple apple): string { return "kept"; }
    private function keep(int n): string { return "hidden"; }
    public static function make(int n): string { return "made of int"; }
    public static function make(string s): string { return "made of string"; }
    public static function only(string s): string { return "only " + s; }
    private static function only(int n): string { return "hidden"; }
}
class BigBag extends Bag {
    @Override public function put(Apple apple): string { return "big Apple"; }
}

function scale(int n): string { return "int"; }
function scale(string s): string { return "string"; }
function scale(int a, int b): string { return "two"; }
function single(int n): string { return "single"; }

function newApple(): Apple { return new Apple(); }
function newBag(): Bag { return new Bag(); }
function newBigBag(): Bag { return new BigBag(); }
