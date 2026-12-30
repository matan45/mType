// MYT-743: an error an operator raises names the instruction.
function rest(float a, float b): float {
    return a % b;
}

print(rest(1.5, 0.0));
