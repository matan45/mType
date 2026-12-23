// MYT-723: Object's equals takes one argument, also behind an interface.
interface Named { function name(): string; }
class Pet implements Named { public function name(): string { return "rex"; } }
Named pet = new Pet();
pet.equals();
