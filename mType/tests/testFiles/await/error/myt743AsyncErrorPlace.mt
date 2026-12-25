// MYT-743: an error of the run time in an async body keeps its code and its
// place on the way to the awaiting code (it was an "async function error").
import * from "../../lib/primitives/Float.mt";

function async rest(float a, float b): Promise<Float> {
    return new Float(a % b);
}

Float result = await rest(1.5, 0.0);
print("never");
