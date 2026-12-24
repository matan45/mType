// `Switch::on = ...` declares no variable, so it is not an unused one
// (MT-W2001), wherever the field is read.
class Switch {
    public static bool on = false;
    public static function state(): bool { return Switch::on; }
}

for (int i = 0; i < 2; i++) {
    Switch::on = i == 0;
    print(Switch::state());
}
