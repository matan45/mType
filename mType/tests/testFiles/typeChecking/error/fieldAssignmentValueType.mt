// The int is stored in a float field: the value is a float.
class Gauge { public float level = 0.0; }
Gauge gauge = new Gauge();
int level = (gauge.level = 5);
print(level);
