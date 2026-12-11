// MYT-600: a bare primitive as an explicit function type argument is rejected
// with the shared primitive-in-generic error. Before MYT-600 the call-site
// lookahead rejected primitive keywords, so `id<int>(5)` failed with an
// unrelated "Unexpected token in primary expression".

function <T> id(T x): T {
    return x;
}

print(id<int>(5));
