// MYT-539: reflective field access. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path (MYT-553): Field.set / Field.get -> __reflect_fieldSet /
// __reflect_fieldGet -> FieldAccessor (access, receiver and value checks) on
// an instance field of a reference type. One set and one get per iteration,
// no allocation. Since MYT-553 a set checks the value's type, so medians
// before it are not comparable.

import * from "../lib/reflect/Class.mt";
import * from "../lib/reflect/Field.mt";

class Slot {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class Holder {
    public Slot cur;

    public constructor(Slot s) {
        this.cur = s;
    }
}

Slot[] pool = new Slot[8];
for (int i = 0; i < 8; i = i + 1) {
    pool[i] = new Slot(i + 1);
}

Holder holder = new Holder(pool[0]);
Field field = Class::forName("Holder").getDeclaredField("cur");

int N = 900000;
int total = 0;
for (int i = 0; i < N; i = i + 1) {
    field.set(holder, pool[i % 8]);
    Slot s = (Slot) field.get(holder);
    total = total + s.v;
}

print("reflection_field_getset_hot total=" + total + " last=" + holder.cur.v);
