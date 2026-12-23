// 100 nested parentheses pass the parser's depth limit (1024 units, 13 per
// level): a normal error. Raising it overflowed the native stack.
int a = ((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((((1))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))))));
print(a);
