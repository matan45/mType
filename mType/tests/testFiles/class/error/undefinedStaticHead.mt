// MYT-748 error: the class of a static field has to exist. It failed only when
// the line ran.
function limit(): int { return Missing::LIMIT; }
print("limit not read");
