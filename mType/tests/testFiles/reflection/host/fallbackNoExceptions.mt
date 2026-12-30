// MYT-541 / MYT-555: bootstrap of a host test for a program that loads no
// exception class at all: a reflection failure ends as a plain runtime error
// whose message still names the intended exception class.

class Holder {
    public int present;

    public constructor() {
        this.present = 1;
    }
}
