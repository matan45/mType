// MYT-747: a call on a value object in a field, with a call as its argument:
// `this.pos.accumulate(this.vel.scale(dt))`, the usual step of a game loop.
// The receiver is read after an argument that may change it. `scale` only
// computes, so nothing has to be kept for that here.

value class Vec {
    public float x;
    public float y;

    public constructor(float x, float y) {
        this.x = x;
        this.y = y;
    }

    public function scale(float f): Vec { return new Vec(this.x * f, this.y * f); }
    public function dot(Vec o): float { return this.x * o.x + this.y * o.y; }
    public function accumulate(Vec by): void {
        this.x = this.x + by.x;
        this.y = this.y + by.y;
    }
}

class Particle {
    public Vec pos = new Vec(0.0, 0.0);
    public Vec vel = new Vec(1.0, 2.0);

    public constructor() { }
    public function step(float dt): void { this.pos.accumulate(this.vel.scale(dt)); }
    public function along(float f): float { return this.pos.dot(this.vel.scale(f)); }
}

Particle p = new Particle();
int iterations = 150000;
float acc = 0.0;
for (int i = 0; i < iterations; i = i + 1) {
    p.step(0.5);
    acc = acc + p.along(0.25);
}

print("value_receiver_argument_hot x=" + p.pos.x + " y=" + p.pos.y + " acc=" + acc);
